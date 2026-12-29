#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0
"""Nested runs with a fake carrier that runs the job on the host."""

import json
import os
from pathlib import Path
import shutil
import signal
import subprocess
import sys
import tempfile
import time
import types
import unittest
from unittest.mock import patch

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "lib/python"))
from rig import nested, sidecar  # noqa: E402

# Directories stand for the disks, so nothing needs to be mounted.
DRIVER = """
import shutil, sys
from pathlib import Path
from rig import nested
work, harness, device, mode = Path(sys.argv[1]), *sys.argv[2:5]
nested.VMM_DIRECTORY = str(work / "inside/vmm")
def make_disk(output, directory, label):
    output.symlink_to(shutil.copytree(directory, output.with_suffix(".files")))
    return output
nested.make_disk = make_disk
system = nested.System("fake", "fake", device, None, None, {}, carrier_arguments={"openvmm": ()})
nested.systems = lambda: {"fake": lambda: system}
nested.prepare_image = lambda system: work / "image"
def carrier(binary, system, image, disks, console, channel):
    if mode == "dies":
        return ["sh", "-c", "echo no such machine; exit 3"]
    job = str(disks[1][0]) + str(work / "inside")
    return [harness, job, system.device, str(channel)]
nested.CARRIERS = {"openvmm": carrier}
disk, _ = nested.pack_vmm(str(work / "vmm.sh"), work)
if not (work / "inside").exists():
    shutil.copytree(disk, work / "inside/vmm")
nested.run({"vmm": str(work / "vmm.sh"), "system": "fake", "carrier": "openvmm",
            "disk": str(disk), "image": "image", "interpreter": None}, sys.argv[5:])
"""


@unittest.skipUnless(shutil.which("cc"), "C compiler required")
class StandInTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.build = tempfile.TemporaryDirectory()
        cls.addClassCleanup(cls.build.cleanup)
        cls.harness = Path(cls.build.name) / "harness"
        subprocess.run(["cc", "-O2", "-Wall", "-Wextra", "-Werror", f"-I{ROOT / 'include'}",
                        "-o", str(cls.harness), str(ROOT / "selftest/rig/test_nested.c"),
                        str(ROOT / "lib/rig/nested.c")], check=True)

    def setUp(self):
        temporary = tempfile.TemporaryDirectory()
        self.addCleanup(temporary.cleanup)
        self.work = Path(temporary.name)

    def start(self, script, *arguments, device="-", mode="runs", **variables):
        vmm = self.work / "vmm.sh"
        vmm.write_text("#!/bin/sh\n" + script)
        vmm.chmod(0o755)
        environment = {**os.environ, "PYTHONPATH": str(ROOT / "lib/python"),
                       "RUST_LOG": "info", "SECRET": "hidden", **variables}
        return subprocess.Popen(
            [sys.executable, "-c", DRIVER, str(self.work), str(self.harness), device, mode,
             *arguments], cwd=self.work, env=environment, stdin=subprocess.DEVNULL,
            stdout=subprocess.PIPE, stderr=subprocess.PIPE)

    def run_vmm(self, script, *arguments, **options):
        process = self.start(script, *arguments, **options)
        output, errors = process.communicate(timeout=30)
        return process.returncode, output, errors

    def test_streams_arguments_and_exit_status_are_those_of_the_vmm(self):
        status, output, errors = self.run_vmm(
            'printf "%s|" "$@"; printf "\\000\\377"; echo oops >&2; '
            'echo "$RUST_LOG$SECRET"; pwd; exit 7\n', "--disk", "path=a b,ro", "")
        self.assertEqual(status, 7)
        self.assertEqual(
            output, b"--disk|path=a b,ro||\0\xffinfo\n" + os.fsencode(self.work) + b"\n")
        self.assertEqual(errors, b"oops\n")

    def test_large_output_arrives_complete(self):
        status, output, _ = self.run_vmm("seq 1 60000\n", "run")
        self.assertEqual(status, 0)
        self.assertEqual(output.split(), [b"%d" % number for number in range(1, 60001)])

    def test_only_marked_lines_of_stdout_reach_the_kernel_log(self):
        log = self.work / "kmsg"
        log.touch()
        status, output, _ = self.run_vmm(
            "echo MARK 1; echo other; echo MARK 2 >&2; echo MARK 3\n", "run",
            NESTED_LOG=str(log))
        self.assertEqual((status, output), (0, b"MARK 1\nother\nMARK 3\n"))
        self.assertEqual(log.read_text(), "<4>rig-nested: MARK 1\n<4>rig-nested: MARK 3\n")

    def test_logs_of_the_system_stay_in_the_requested_directory(self):
        logs = self.work / "logs"
        logs.mkdir()
        self.run_vmm("echo started\n", "run", mode="dies", **{nested.LOGS: str(logs)})
        self.assertIn("no such machine", (logs / "carrier.log").read_text())

    def test_a_signal_that_ends_the_vmm_ends_the_stand_in(self):
        self.assertEqual(self.run_vmm("kill -SEGV $$\n", "run")[0], -signal.SIGSEGV)

    def test_a_system_that_cannot_run_the_vmm_is_no_failure_of_the_vmm(self):
        for options, reason in (({"device": "/dev/missing-hypervisor"}, b"missing-hypervisor"),
                                ({"mode": "dies"}, b"no such machine")):
            with self.subTest(options=options):
                self.setUp()
                status, output, errors = self.run_vmm("echo started\n", "run", **options)
                self.assertEqual((status, output), (nested.FAILURE, b""))
                self.assertIn(reason, errors)

    def test_termination_ends_the_carrier_and_removes_the_run(self):
        for number, pattern in ((signal.SIGTERM, "run-*"), (signal.SIGKILL, "run-*/job.img")):
            with self.subTest(signal=number), tempfile.TemporaryDirectory() as directory:
                self.work = Path(directory)
                process = self.start("echo up; sleep 60\n", "run")
                self.assertEqual(process.stdout.readline(), b"up\n")
                process.send_signal(number)
                process.communicate(timeout=10)
                self.assertEqual(process.returncode, -number)
                time.sleep(0.1)
                self.assertNotIn(str(self.harness), subprocess.run(
                    ["ps", "-eo", "args"], capture_output=True, text=True).stdout)
                self.assertEqual(list(self.work.glob(pattern)), [])

    @unittest.skipUnless(shutil.which("mkfs.ext4"), "mkfs.ext4 required")
    def test_disks_are_told_apart_by_their_labels(self):
        with patch.object(nested, "libraries", return_value=({}, None)):
            (self.work / "vmm.sh").write_text("#!/bin/sh\n")
            vmm, _ = nested.pack_vmm(str(self.work / "vmm.sh"), self.work)
        job = nested.pack_job(self.work, "vmm.sh", [], None)
        for disk, label in ((vmm, "rig-vmm"), (job, "rig-job")):
            matches = [name for name in ("rig-vmm", "rig-job") if not subprocess.run(
                [str(self.harness), "label", str(disk), name]).returncode]
            self.assertEqual(matches, [label])

    def test_information_calls_do_not_start_a_system(self):
        self.assertEqual(self.run_vmm('echo "$@"\n', "--version", mode="dies"),
                         (0, b"--version\n", b""))


class PackingTests(unittest.TestCase):
    def test_paths_are_found_in_every_option_syntax(self):
        self.assertEqual(
            [str(path) for path in nested.named_paths([
                "--kernel", "/k/image", "path=/d/disk.raw,readonly=on", "file:/d/other.img,ro",
                "console=ttyS0 rdinit=/init", "src=/dev/urandom", "raw", "/k/image"])],
            ["/k/image", "/d/disk.raw", "/d/other.img", "/init"])

    def test_the_hypervisor_a_runner_names_becomes_the_one_of_the_system(self):
        given = ["--hypervisor", "kvm", "--hv", "-c", "--hypervisor"]
        with patch.object(nested, "detect", return_value="openvmm"):
            self.assertEqual(nested.adapt("openvmm", given, "mshv"),
                             ["--hypervisor", "mshv", *given[2:]])
        with patch.object(nested, "detect", return_value="ch"):
            self.assertEqual(nested.adapt("cloud-hypervisor", given, "mshv"), given)

    def test_a_job_holds_named_files_and_directories_for_new_ones(self):
        with tempfile.TemporaryDirectory() as directory:
            work, data = Path(directory) / "work", Path(directory) / "data"
            work.mkdir()
            data.mkdir()
            (data / "disk.raw").write_bytes(b"content")
            with patch.object(nested, "make_disk", side_effect=lambda output, staged, label:
                              shutil.copytree(staged, output)):
                job = nested.pack_job(work, "vmm", [f"path={data}/disk.raw,ro",
                                                    f"path={data}/api.sock"], None)
            inside = Path(f"{job}{data}")
            self.assertEqual([path.name for path in inside.iterdir()], ["disk.raw"])
            self.assertEqual((inside / "disk.raw").read_bytes(), b"content")
            self.assertEqual((Path(job) / ".nested/argv").read_bytes().split(b"\0")[0],
                             b"/.nested/vmm/vmm")


class OptionTests(unittest.TestCase):
    def test_options_of_a_stand_in_reach_the_provider_in_both_processes(self):
        seen = []

        def provider(**options):
            seen.append(options)
            return nested.System("fake", "fake", "", None, None, {},
                                 carrier_arguments={"openvmm": ()})

        with patch.object(nested, "systems", return_value={"fake": provider}), \
             patch.object(nested, "detect", return_value="openvmm"), \
             patch.object(nested, "prepare_image"), \
             patch.object(nested, "pack_vmm", return_value=("disk", None)):
            path = nested.stand_in("/bin/sh", "fake", "/bin/sh", kernel="/k")
            settings = json.loads(eval(  # The script holds the settings as a literal.
                path.read_text().split("json.loads(")[1].split("), sys.argv")[0]))
            with patch.object(nested, "pack_job", side_effect=RuntimeError("enough")), \
                 patch.object(nested.signal, "signal"), self.assertRaises(SystemExit):
                nested.run({**settings, "disk": str(path)}, ["run"])
        self.assertEqual(seen, [{"kernel": "/k"}] * 2)

    def test_only_the_vmm_of_a_nested_run_is_replaced(self):
        cases = ((["--vmm", "/v", "T1"], ["--vmm", "/s", "T1"]), (["--vmm=/v"], ["--vmm=/s"]),
                 (["-j", "2", "-m", "/v"], ["-j", "2", "-m", "/s"]))
        with patch.object(nested, "stand_in", return_value="/s") as stand_in, \
             patch.dict(os.environ):
            for arguments, expected in cases:
                with self.subTest(arguments=arguments):
                    self.assertEqual(nested.apply_options(arguments), arguments)
                    self.assertEqual(nested.apply_options(
                        ["--nested", "mshv", "--carrier", "/c", *arguments]), expected)
                    stand_in.assert_called_with("/v", "mshv", "/c")
            for arguments in (["--nested", "mshv", "T1"], ["--carrier", "/c", "--vmm", "/v"]):
                with self.subTest(arguments=arguments), self.assertRaises(RuntimeError):
                    nested.apply_options(arguments)

    def test_host_actions_are_unreachable_only_in_a_nested_run(self):
        actions = types.SimpleNamespace(run=lambda context: None)
        with patch.dict(os.environ):
            os.environ.pop(nested.ENVIRONMENT, None)
            self.assertIsNone(sidecar.unavailable(actions, "x.py", "ch"))
            os.environ[nested.ENVIRONMENT] = "mshv"
            self.assertIn("nested", sidecar.unavailable(actions, "x.py", "ch"))
            self.assertIsNone(sidecar.unavailable(types.SimpleNamespace(), "x.py", "ch"))


if __name__ == "__main__":
    unittest.main()
