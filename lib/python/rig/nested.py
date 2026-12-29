# SPDX-License-Identifier: Apache-2.0
"""Run a VMM inside a VM that provides another hypervisor.

stand_in() returns an executable that behaves like a given VMM. It takes the
arguments of the VMM, runs it one level deeper and returns its stdout, stderr
and exit status. Code that starts a VMM as a process needs no change.

Two parts can be exchanged. A carrier is the outer VMM. A system is the Linux
with a hypervisor that the carrier boots. Packages beside rig provide systems
through a systems() function in their system module.
"""

import argparse
import atexit
import ctypes
from dataclasses import dataclass, field
import importlib
import json
import os
from pathlib import Path
import re
import resource
import shutil
import signal
import struct
import subprocess
import sys
import tempfile
import time

from rig import LIBRARY, boot, process
from rig.cli import executable
from rig.vmm import LaunchConfig, OpenVmm, detect

ROOT = LIBRARY.parents[1]
LABEL = "RIGNESTED"
PR_SET_PDEATHSIG = 1
PRCTL = ctypes.CDLL(None).prctl
# Tells code in the runner that VMMs run in a nested system.
ENVIRONMENT = "RIG_NESTED"
# Names a directory that keeps console.log and carrier.log of a run.
LOGS = "RIG_NESTED_LOGS"
# Exit status of the stand in when the VMM could not run, not of the VMM itself.
FAILURE = 125
START_TIMEOUT = 120
SPARE_DISK_SPACE = 512 << 20
MAGIC = b"RIG-NESTED-1\n"
# Calls with these arguments start no VM and run on the host.
INFORMATION = {"-h", "--help", "-V", "--version", "-version", "help"}
KEPT_ENVIRONMENT = re.compile(r"(?:RUST|OPENVMM|ASAN|UBSAN|LLVM)_\w+|LANG|TERM")
VMM_DIRECTORY = "/.nested/vmm"


@dataclass(frozen=True)
class System:
    """A Linux with a hypervisor and what a carrier needs to boot it."""

    name: str
    hypervisor: str
    device: str
    kernel: Path
    firmware: Path
    files: dict
    checks: list = field(default_factory=list)
    cmdline: str = ""
    before_linux: str = ""
    # Further arguments per carrier. A carrier without an entry is refused.
    carrier_arguments: dict = field(default_factory=dict)
    cpus: int = 4
    memory: str = "3G"


def openvmm_carrier(binary, system, image, disks, console, channel):
    """Return the OpenVMM command that boots image with disks as NVMe namespaces."""
    config = LaunchConfig(cpus=system.cpus, memory=system.memory,
                          firmware=image.parent / "firmware.fd", boot_disk=image)
    command = OpenVmm(binary).build_launch_cmd(
        config, hypervisor="kvm", serial=f"file={console}", exit_on_guest_end=True,
        crash_exit_code=1)
    command += ["--com2", f"file={channel}", "--nested-virt",
                *system.carrier_arguments[OpenVmm.name],
                "--pcie-root-port", "rc0:nested", "--nvme-pci", "id=nested,pcie_port=nested"]
    for disk, read_only in disks:
        command += ["--disk", f"file:{disk},on=nested" + (",ro" if read_only else "")]
    return command


CARRIERS = {OpenVmm.name: openvmm_carrier}


def output_directory():
    return ROOT / os.environ.get("TARGET", "target") / "rig/nested"


def systems():
    """Return the providers of nested systems by name."""
    found = {}
    for module in sorted(LIBRARY.glob("*/system.py")):
        for name, provider in importlib.import_module(
                f"{module.parent.name}.system").systems().items():
            if name in found:
                raise RuntimeError(f"Nested system {name} has two providers")
            found[name] = provider
    return found


class Records:
    """Decode the byte channel of lib/rig/nested.c."""

    def __init__(self):
        self.pending = b""
        self.started = False

    def feed(self, data):
        """Return the complete (type, data) records after adding data."""
        self.pending += data
        if not self.started:
            _, found, rest = self.pending.partition(MAGIC)
            if not found:
                # Firmware may use the port before the system starts.
                self.pending = self.pending[-len(MAGIC):]
                return []
            self.started = True
            self.pending = rest
        records = []
        while len(self.pending) >= 3:
            kind, length = struct.unpack_from("<cH", self.pending)
            if len(self.pending) < 3 + length:
                break
            records.append((kind.decode("latin-1"), self.pending[3:3 + length]))
            self.pending = self.pending[3 + length:]
        return records


def make_disk(output, directory, label):
    """Create an ext4 image with the contents of directory and room to write."""
    used = sum(path.lstat().st_size for path in directory.rglob("*") if path.is_file())
    with open(output, "xb") as disk:
        # Whole MiB suit every sector size.
        disk.truncate((used + used // 10 + SPARE_DISK_SPACE >> 20) + 1 << 20)
    subprocess.run(["mkfs.ext4", "-q", "-F", "-m", "0", "-O", "^has_journal", "-L", label,
                    "-d", str(directory), str(output)], check=True, stdout=subprocess.DEVNULL)
    return output


def libraries(binary):
    """Return the shared libraries by name and the program interpreter of an ELF file."""
    result = subprocess.run(["ldd", str(binary)], capture_output=True, text=True)
    if "not a dynamic executable" in result.stdout + result.stderr:
        return {}, None
    if result.returncode or "not found" in result.stdout:
        raise RuntimeError(f"Cannot resolve the libraries of {binary}: "
                           f"{(result.stderr or result.stdout).strip()}")
    needed, interpreter = {}, None
    for line in result.stdout.splitlines():
        words = line.split()
        if "=>" in words:
            path = Path(words[2])
            # Prefer a build for every CPU over one for the features of the host.
            plain = Path(re.sub(r"/glibc-hwcaps/[^/]+", "", str(path)))
            needed[words[0]] = plain if plain.is_file() else path
        elif words and words[0].startswith("/"):
            interpreter = Path(words[0])
    return needed, interpreter


def pack_vmm(vmm, work):
    """Create the read only disk with the VMM and its libraries."""
    staged = work / "vmm"
    (staged / "lib").mkdir(parents=True)
    needed, interpreter = libraries(vmm)
    for name, path in needed.items():
        shutil.copyfile(path, staged / "lib" / name)
        (staged / "lib" / name).chmod(0o755)
    program = staged / Path(vmm).name
    if shutil.which("strip") is None or subprocess.run(
            ["strip", "--strip-debug", "-o", str(program), str(vmm)],
            stderr=subprocess.DEVNULL).returncode:
        shutil.copyfile(vmm, program)
    program.chmod(0o755)
    disk = make_disk(work / "vmm.img", staged, "rig-vmm")
    shutil.rmtree(staged)
    return disk, interpreter


def named_paths(arguments):
    """Return the absolute paths that VMM arguments name, in any key=value syntax."""
    paths = []
    for argument in arguments:
        for word in re.split(r"[,=:\s]+", argument):
            path = Path(os.path.abspath(word)) if "/" in word else None
            if path and path not in paths and path.parts[1:2] not in (
                    ("dev",), ("proc",), ("sys",), ()):
                paths.append(path)
    return paths


def adapt(vmm, arguments, hypervisor):
    """Select the hypervisor of the system where a runner named the one of the host."""
    arguments = list(arguments)
    if detect(vmm) == OpenVmm.name and "--hypervisor" in arguments[:-1]:
        arguments[arguments.index("--hypervisor") + 1] = hypervisor
    return arguments


def pack_job(work, name, arguments, interpreter):
    """Create the disk with the arguments of one run and every file they name."""
    staged = work / "job"
    control = staged / VMM_DIRECTORY[1:]
    control.mkdir(parents=True)

    def inside(path):
        return staged / str(path).lstrip("/")

    for directory in ("tmp", "run"):
        (staged / directory).mkdir(exist_ok=True)
    inside(os.getcwd()).mkdir(parents=True, exist_ok=True)
    # User mode networks of a VMM refuse to start without a name server.
    inside("/etc").mkdir(exist_ok=True)
    inside("/etc/resolv.conf").write_text("nameserver 127.0.0.1\n")
    for path in named_paths(arguments):
        if path.is_file():
            inside(path).parent.mkdir(parents=True, exist_ok=True)
            subprocess.run(["cp", "--sparse=always", "--dereference", "--no-preserve=mode",
                            str(path), str(inside(path))], check=True)
        elif path.is_dir():
            inside(path).mkdir(parents=True, exist_ok=True)
        elif path.parent.is_dir():
            # A socket or an output file that the VMM creates
            inside(path).parent.mkdir(parents=True, exist_ok=True)
    if interpreter is not None:
        inside(interpreter).parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(interpreter, inside(interpreter))
        inside(interpreter).chmod(0o755)
    environment = {key: value for key, value in os.environ.items()
                   if KEPT_ENVIRONMENT.fullmatch(key)}
    environment.update(PATH=os.defpath, HOME="/tmp", LD_LIBRARY_PATH=f"{VMM_DIRECTORY}/lib")
    for file, strings in (("argv", [f"{VMM_DIRECTORY}/{name}", *arguments]),
                          ("env", [f"{key}={value}" for key, value in environment.items()]),
                          ("cwd", [os.getcwd()])):
        (control.parent / file).write_bytes(
            b"".join(os.fsencode(string) + b"\0" for string in strings))
    disk = make_disk(work / "job.img", staged, "rig-job")
    shutil.rmtree(staged)
    return disk


def prepare_image(system):
    """Return the cached boot image of system. Image tools print to stderr."""
    initramfs = output_directory() / "initramfs.cpio.gz"
    if not initramfs.is_file():
        raise RuntimeError(f"No init for nested systems at {initramfs}. Run make rig-nested.")
    return boot.prepare_image(
        output_directory() / "boot", system.kernel, initramfs, system.firmware,
        f"console=ttyS0,115200 rdinit=/init panic=-1 rig-nested.device={system.device} "
        f"{system.cmdline}".strip(),
        files=system.files, label=LABEL, title=f"Nested {system.name}",
        before_linux=system.before_linux, checks=system.checks, log=sys.stderr)


def end_with_parent():
    """Have the kernel end this process when the stand in dies, even by SIGKILL."""
    PRCTL(PR_SET_PDEATHSIG, signal.SIGKILL)


def carry(command, console, channel, job):
    """Run a carrier until the VMM inside ends. Return the wait status of the VMM.

    The disk job is removed once the VMM runs, since the carrier has it open
    and a runner may kill this process without a chance to clean up.
    """
    records = Records()
    ready = False
    deadline = time.monotonic() + START_TIMEOUT
    # A writer that is not there yet must not look like the end of the stream.
    source = os.open(channel, os.O_RDWR | os.O_NONBLOCK)

    log_path = console.with_name("carrier.log")

    def fail(reason):
        lines = [reason]
        for path in (log_path, console):
            if path.exists():
                text = path.read_text(errors="replace").splitlines()
                lines += [line for line in text if line.strip()][-5:]
        raise RuntimeError("\n".join(lines))

    try:
        with open(log_path, "wb") as log, process.spawn(
                command, stdin=subprocess.PIPE, stdout=log, stderr=log,
                start_new_session=False,
                preexec_fn=end_with_parent) as (carrier, _):
            while True:
                ended = carrier.poll() is not None
                try:
                    data = os.read(source, 65536)
                except BlockingIOError:
                    data = b""
                for kind, content in records.feed(data):
                    if kind == "O":
                        os.write(1, content)
                    elif kind == "E":
                        os.write(2, content)
                    elif kind == "R":
                        ready = True
                        job.unlink()
                    elif kind == "X":
                        return struct.unpack("<I", content)[0]
                    elif kind == "F":
                        fail("The nested system could not start the VMM: "
                             + content.decode(errors="replace"))
                    else:
                        fail(f"Unknown record {kind!r} from the nested system")
                if data:
                    continue
                if ended:
                    fail(f"The carrier ended with status {carrier.returncode} "
                         f"{'after' if ready else 'before'} the VMM started")
                if not ready and time.monotonic() > deadline:
                    fail(f"The nested system did not start within {START_TIMEOUT}s")
                time.sleep(0.01)
    finally:
        os.close(source)


class Terminated(BaseException):
    """A signal asked the stand in to end."""


def leave(status):
    """End this process the way the VMM ended."""
    if os.WIFSIGNALED(status):
        number = os.WTERMSIG(status)
        resource.setrlimit(resource.RLIMIT_CORE, (0, 0))
        signal.signal(number, signal.SIG_DFL)
        os.kill(os.getpid(), number)
    sys.exit(os.WEXITSTATUS(status))


def run(settings, arguments):
    """Act as the VMM that settings describe."""
    vmm = settings["vmm"]
    if not arguments or INFORMATION.intersection(arguments):
        os.execv(vmm, [vmm, *arguments])

    def terminate(number, frame):
        raise Terminated(number)

    for number in (signal.SIGTERM, signal.SIGHUP, signal.SIGINT):
        signal.signal(number, terminate)
    try:
        with tempfile.TemporaryDirectory(
                prefix="run-", dir=Path(settings["disk"]).parent) as directory:
            work = Path(directory)
            system = systems()[settings["system"]](**settings.get("options", {}))
            interpreter = settings["interpreter"]
            job = pack_job(work, Path(vmm).name, adapt(vmm, arguments, system.hypervisor),
                           Path(interpreter) if interpreter else None)
            console = Path(os.environ.get(LOGS, work)) / "console.log"
            channel = work / "channel"
            os.mkfifo(channel)
            command = CARRIERS[detect(settings["carrier"])](
                settings["carrier"], system, Path(settings["image"]),
                [(settings["disk"], True), (job, False)], console, channel)
            status = carry(command, console, channel, job)
    except (OSError, RuntimeError, ValueError, KeyError, subprocess.SubprocessError) as error:
        print(f"rig-nested: {error}", file=sys.stderr, flush=True)
        sys.exit(FAILURE)
    except Terminated as error:
        # A wait status of a process that this signal ended
        status = error.args[0]
    leave(status)


def stand_in(vmm, system, carrier="openvmm", **options):
    """Return the path of an executable that runs vmm inside system.

    The path has the file name of vmm. It is removed when this process exits.
    options go to the provider of the system.
    """
    providers = systems()
    if system not in providers:
        raise RuntimeError(f"Unknown nested system {system}. "
                           f"Available: {', '.join(sorted(providers)) or 'none'}")
    vmm, carrier = os.path.abspath(executable(vmm)), os.path.abspath(executable(carrier))
    provided = providers[system](**options)
    if detect(carrier) not in CARRIERS.keys() & provided.carrier_arguments.keys():
        raise RuntimeError(f"{carrier} cannot carry the nested system {system}")
    directory = Path(tempfile.mkdtemp(prefix="rig-vmm-"))
    atexit.register(shutil.rmtree, directory, ignore_errors=True)
    image = prepare_image(provided)
    disk, interpreter = pack_vmm(vmm, directory)
    settings = {"vmm": vmm, "system": system, "options": options, "carrier": carrier,
                "disk": str(disk),
                "image": str(image),
                "interpreter": str(interpreter) if interpreter else None}
    path = directory / Path(vmm).name
    path.write_text(
        f"#!{sys.executable}\nimport json\nimport sys\n"
        f"sys.path.insert(0, {str(LIBRARY)!r})\nfrom rig import nested\n"
        f"nested.run(json.loads({json.dumps(settings)!r}), sys.argv[1:])\n")
    path.chmod(0o755)
    return path


def apply_options(arguments):
    """Replace the VMM of a runner command line when it asks for a nested system.

    Takes --nested SYSTEM and --carrier PATH out of arguments. Without
    --nested the arguments stay as they are.
    """
    parser = argparse.ArgumentParser(prog="nested runs", add_help=False, allow_abbrev=False)
    parser.add_argument("--nested", metavar="SYSTEM")
    parser.add_argument("--carrier", metavar="PATH", default="openvmm")
    options, rest = parser.parse_known_args(arguments)
    if options.nested is None:
        if len(rest) != len(arguments):
            raise RuntimeError("--carrier needs --nested SYSTEM")
        return arguments
    for index, argument in enumerate(rest):
        name, assigned, value = argument.partition("=")
        if name not in ("-m", "--vmm"):
            continue
        if not assigned:
            if index + 1 == len(rest):
                break
            value = rest[index + 1]
        path = str(stand_in(value, options.nested, options.carrier))
        os.environ[ENVIRONMENT] = options.nested
        return ([*rest[:index], f"{name}={path}", *rest[index + 1:]] if assigned else
                [*rest[:index + 1], path, *rest[index + 2:]])
    raise RuntimeError("--nested needs the VMM under test given with --vmm PATH")
