# SPDX-License-Identifier: Apache-2.0
"""Build and run the MSHV selftests that a kernel source tree carries."""

import argparse
from collections import Counter
from dataclasses import dataclass, field
import fnmatch
import json
import os
from pathlib import Path
import re
import select
import shutil
import subprocess
import sys
import time
import uuid

from rig import nested, process, reporting
from rig.artifacts import sha256
from rig.cli import executable, positive_int, positive_seconds
from rig.metadata import host_metadata

ROOT = Path(__file__).resolve().parents[3]
SOURCE = "tools/testing/selftests/drivers/mshv"
PROGRAM = "mshv"
RECORD = "kselftest.json"
SYSTEM = "mshv"
# The harness ends a case after 30 seconds unless the case sets another limit.
SILENCE = 60
# Show kernel warnings and note in the kernel log when each case starts.
CMDLINE = "loglevel=5 printk.devkmsg=on rig-nested.mark=RUN"
DETAILS = 10

RUN = re.compile(r"#\s+RUN\s+(\S+) \.\.\.$")
RESULT = re.compile(r"(not ok|ok) \d+ (\S+)(?: # (SKIP|XFAIL|XPASS) ?(.*))?$")
# Harness lines on stderr name their case. A SKIP line repeats the reason of the result.
NAMED = re.compile(r"# (?:[^\s:]+:\d+:(\w+):|(\w+): )")
SKIPPED = re.compile(r"#\s+SKIP\s")
PLAN = re.compile(r"1\.\.(\d+)$")
LOG_PREFIX = re.compile(r"^(?:\[[^\]]*\]\s*)*")
KERNEL_PROBLEM = re.compile(
    r"(?:WARNING: |BUG: |kernel BUG at |Oops: |UBSAN: |INFO: task |rcu: INFO: |"
    r"general protection fault|Kernel panic - not syncing: )")


def build(target, source):
    """Build the selftests of source into target and record whether it has any."""
    source, output = Path(source).resolve(), target / "kselftest"
    selftests = source / SOURCE
    record = {"source": str(source), "binary": None}
    if output.exists():
        shutil.rmtree(output)
    output.mkdir(parents=True)
    if (selftests / "Makefile").is_file():
        headers, objects = output / "headers", output / "build"
        headers.mkdir()
        objects.mkdir()
        # Options of the Make that started this build do not concern the kernel.
        environment = {key: value for key, value in os.environ.items()
                       if key not in ("MAKEFLAGS", "MFLAGS", "MAKELEVEL", "MAKEOVERRIDES",
                                      "CFLAGS", "CPPFLAGS", "LDFLAGS", "TARGET")}
        subprocess.run(["make", "-s", "-C", str(source), f"O={headers}", "ARCH=x86", "headers"],
                       env=environment, check=True)
        subprocess.run(["make", "-C", str(selftests), "ARCH=x86", f"OUTPUT={objects}",
                        f"KHDR_INCLUDES=-isystem {headers / 'usr/include'}", "LDFLAGS=-static",
                        f"CC={os.environ.get('CC') or 'gcc'}"], env=environment, check=True)
        binary = output / PROGRAM
        shutil.copy2(objects / PROGRAM, binary)
        shutil.rmtree(headers)
        shutil.rmtree(objects)
        record["binary"] = str(binary)
        print(binary, flush=True)
    else:
        print(f"{source} has no MSHV selftests", flush=True)
    (output / RECORD).write_text(json.dumps(record, indent=2) + "\n")


def parse_list(text):
    """Return the full case names from the padded table that -l prints."""
    cases, fixture, variants, tests = [], None, [], []

    def finish():
        for variant in variants or [None]:
            cases.extend(".".join(filter(None, (fixture, variant, test))) for test in tests)

    for line in text.splitlines():
        if line.startswith("#") or not line.strip():
            continue
        if not line.strip("-"):
            finish()
            fixture, variants, tests = None, [], []
            continue
        columns = []
        for width in (20, 25):
            word = "" if line[:1] == " " else line.split(" ", 1)[0]
            columns.append(word)
            line = line[max(width, len(word)) + 1:]
        fixture = columns[0] or fixture
        if columns[1]:
            variants.append(columns[1])
        if line.strip():
            tests.append(line.strip())
    finish()
    return cases


def list_cases(binary):
    result = subprocess.run([binary, "-l"], capture_output=True, text=True, timeout=30)
    cases = parse_list(result.stderr)
    if not cases:
        raise RuntimeError(f"{binary} lists no test cases")
    return cases


def choose(cases, wanted):
    """Return the cases that names, groups or patterns ask for, in their own order."""
    selected = set()
    for name in wanted:
        found = {case for case in cases if case.startswith(name + ".")
                 or fnmatch.fnmatchcase(case, name)}
        if not found:
            raise RuntimeError(f"No kernel selftest matches {name}. Use --list.")
        selected |= found
    return [case for case in cases if case in selected] if wanted else list(cases)


@dataclass
class Boot:
    """What one start of the selftest program reported."""

    results: dict = field(default_factory=dict)
    details: dict = field(default_factory=dict)
    early: dict = field(default_factory=dict)
    running: str = None
    planned: int = None
    problems: list = field(default_factory=list)
    status: int = None
    started: bool = False
    silent: bool = False
    message: str = ""

    def output(self, line):
        """Follow one line of stdout. Return the case that starts with it."""
        self.started = True
        if match := PLAN.fullmatch(line):
            self.planned = int(match[1])
        elif match := RUN.fullmatch(line):
            self.running = match[1]
            self.details[self.running] = self.early.pop(self.running.rpartition(".")[2], [])
            return self.running
        elif match := RESULT.fullmatch(line):
            status = match[3] or ("PASS" if match[1] == "ok" else "FAIL")
            self.results[match[2]] = (status, match[4] or "")
            self.running = None
        return None

    def diagnostic(self, line, last):
        """Keep a line of stderr with the case that it names or that ran last.

        The line can arrive before the line of stdout that starts its case.
        """
        if self.message or line.startswith("rig-nested: "):
            self.message += "\n" * bool(self.message) + line.removeprefix("rig-nested: ")
            return
        if line.endswith(": Test failed") or SKIPPED.match(line):
            return
        named = NAMED.match(line)
        name = named and (named[1] or named[2])
        if name and (last is None or last.rpartition(".")[2] != name):
            last = next((case for case in reversed(self.results)
                         if case.endswith("." + name)), None)
        lines = (self.details.setdefault(last, []) if last else
                 self.early.setdefault(name, []) if name else None)
        if lines is not None:
            lines.append(line.removeprefix("# ").strip())

    @property
    def complete(self):
        return self.running is None and self.planned is not None \
            and len(self.results) >= self.planned


def kernel_problems(log):
    """Return the problems in the kernel log, each with the case that ran."""
    found, case = [], None
    for line in log.read_text(errors="replace").splitlines() if log.is_file() else ():
        line = LOG_PREFIX.sub("", line).strip()
        if match := RUN.fullmatch(line.removeprefix("rig-nested: ")):
            case = match[1]
        elif KERNEL_PROBLEM.match(line):
            found.append({"message": line, "case": case})
    return found


def read_lines(proc, limit):
    """Yield (is stderr, line) from both streams. Raise TimeoutError after a silence.

    limit() is the longest silence in seconds. Diagnostics come before the
    stdout that was written after them.
    """
    streams = {proc.stdout.fileno(): b"", proc.stderr.fileno(): b""}
    errors = proc.stderr.fileno()

    def read(fd):
        data = os.read(fd, 65536)
        *lines, rest = (streams[fd] + data).split(b"\n")
        if data:
            streams[fd] = rest
        else:
            del streams[fd]
            lines += [rest] if rest else []
        return [(fd == errors, line + b"\n") for line in lines]

    while streams:
        ready = select.select(list(streams), [], [], limit())[0]
        if not ready:
            raise TimeoutError
        output = [item for fd in ready if fd != errors for item in read(fd)]
        if errors in streams and select.select([errors], [], [], 0)[0]:
            yield from read(errors)
        yield from output


def run_boot(command, logs, silence, started, *, console=False):
    """Run the program in one nested system. started(boot) is called between cases."""
    logs.mkdir(parents=True)
    boot, last = Boot(), None
    environment = {**os.environ, nested.LOGS: str(logs)}
    with (logs / "output.log").open("wb") as log, process.spawn(
            command, stdout=subprocess.PIPE, stderr=subprocess.PIPE,
            env=environment) as (proc, _):
        try:
            for diagnostic, line in read_lines(proc, lambda: silence + (
                    0 if boot.started else nested.START_TIMEOUT)):
                log.write(line)
                text = line.decode(errors="replace").rstrip("\r\n")
                if console:
                    print(text, flush=True)
                if diagnostic:
                    boot.diagnostic(text, last)
                elif case := boot.output(text):
                    last = case
                    started(boot)
            boot.status = proc.wait()
        except TimeoutError:
            boot.silent = True
            process.kill_process(proc)
    boot.problems = kernel_problems(logs / "console.log")
    started(boot)
    return boot


class Report:
    """Print the results of a run and collect them for results.json."""

    def __init__(self, total, *, quiet=False):
        self.color = sys.stdout.isatty()
        self.total, self.quiet = total, quiet
        self.cases, self.problems, self.status = [], [], 0

    def show(self, status, name, lines=()):
        tag = f"[{status}]".ljust(8)
        if self.color:
            tag = f"{reporting.STYLES[status][0]}{tag}{reporting.RESET}"
        print(f"{tag} {name}", flush=True)
        for line in lines:
            print(reporting.format_detail(line, self.color), flush=True)

    def case(self, name, status, reason, details, iteration):
        self.cases.append({"name": name, "status": status, "reason": reason,
                           "details": details, "iteration": iteration})
        if status == "FAIL":
            self.status = max(self.status, 1)
        lines = [reason] if reason else []
        if status == "FAIL":
            lines += details[:DETAILS]
            if len(details) > DETAILS:
                lines.append(f"{len(details) - DETAILS} more lines in the log")
        if not self.quiet:
            self.show(status, name, lines)

    def kernel(self, problems):
        self.problems += problems
        for problem in problems:
            self.status = max(self.status, 1)
            case = f"near {problem['case']}" if problem["case"] else "before the first case"
            self.show("FAIL", "Kernel log", [problem["message"], case])

    def infra(self, message):
        self.status = 2
        self.show("INFRA", "MSHV selftests", message.splitlines())

    def summary(self):
        counts = Counter(case["status"] for case in self.cases)
        print(reporting.format_summary(counts, len(self.cases), self.color))
        if self.problems:
            print(f"{len(self.problems)} problem(s) in the kernel log")


def run_cases(command, selected, arguments, directory, args, report, iteration):
    """Run the selected cases and go on in a new system after one that hangs."""
    pending = list(selected)
    while pending or arguments:
        logs = directory / f"boot-{len(list(directory.glob('boot-*'))) + 1}"
        shown = set()

        def results(boot):
            for name, (status, reason) in boot.results.items():
                if name not in shown:
                    shown.add(name)
                    report.case(name, status, reason,
                                boot.details.setdefault(name, []), iteration)

        options = arguments or [word for name in pending for word in ("-r", name)]
        boot = run_boot([command, *options], logs, args.timeout, results, console=args.console)
        report.kernel(boot.problems)
        lost = boot.silent or boot.status == nested.FAILURE
        if lost and boot.running is None and (boot.started or boot.problems):
            # The last lines can get lost with the system. Cases run in this order.
            boot.running = next((name for name in pending if name not in shown), None)
        if boot.running is not None:
            reason = (f"No output for {args.timeout:g} seconds" if boot.silent else
                      boot.message.partition("\n")[0]
                      or f"The program ended with status {boot.status}")
            report.case(boot.running, "FAIL", reason, [
                *boot.details.get(boot.running, []), f"log: {logs / 'output.log'}"], iteration)
            shown.add(boot.running)
        elif lost:
            return report.infra(boot.message or "The nested system does not answer. "
                                f"See {logs / 'console.log'}")
        elif arguments and boot.planned is None:
            # Options such as -l print text instead of results.
            if not args.console:
                print((logs / "output.log").read_text(errors="replace"), end="")
            report.status = max(report.status, 1 if boot.status not in (0, 4) else 0)
        elif not boot.complete:
            return report.infra(f"The program reported {len(boot.results)} of {boot.planned} "
                                f"cases. See {logs / 'output.log'}")
        if arguments:
            if boot.running is not None:
                print("The remaining cases did not run")
            return None
        left = [name for name in pending if name not in shown]
        if len(left) == len(pending):
            return report.infra(f"No case ran. See {logs / 'output.log'}")
        pending = left
    return None


def find_binary(target, binary):
    """Return the selftest program, or None when the kernel tree has none."""
    if binary is not None:
        return executable(binary)
    try:
        record = json.loads((target / "kselftest" / RECORD).read_text())
    except FileNotFoundError:
        raise RuntimeError("No kernel selftests were built. Run make mshv-kernel "
                           "MSHV_SOURCE=PATH or make mshv-kselftest MSHV_SOURCE=PATH, or "
                           "select a program with --binary PATH.") from None
    if record["binary"] is None:
        print(f"[SKIP]   The kernel tree {record['source']} has no MSHV selftests")
        return None
    return executable(record["binary"])


def parse_args(argv):
    arguments = []
    if "--" in argv:
        index = argv.index("--")
        argv, arguments = argv[:index], argv[index + 1:]
    parser = argparse.ArgumentParser(
        prog=f"{Path(sys.argv[0]).name} kselftest", allow_abbrev=False,
        usage="%(prog)s [options] [CASE ...] [-- ARGUMENT ...]",
        description="Run the MSHV selftests of the kernel in Linux on nested Hyper-V.",
        epilog="Arguments after -- go to the selftest program unchanged.")
    parser.add_argument("cases", nargs="*", metavar="CASE",
                        help="Case, group or shell pattern (default: all)")
    parser.add_argument("--list", action="store_true", help="Show the cases")
    parser.add_argument("--vmm", default="openvmm", help="OpenVMM executable")
    parser.add_argument("--binary", type=Path, help="Selftest program built elsewhere")
    parser.add_argument("--kernel", type=Path,
                        help="Kernel image (default: the last make mshv-kernel)")
    parser.add_argument("--timeout", type=positive_seconds, default=SILENCE, metavar="SECONDS",
                        help="Longest time without output (default: %(default)s)")
    parser.add_argument("--repeat", type=positive_int, default=1)
    parser.add_argument("-c", "--console", action="store_true",
                        help="Show the output of the selftest program")
    parser.add_argument("--output", type=Path, help="New directory for results and logs")
    args = parser.parse_args(argv)
    if arguments and (args.cases or args.list):
        parser.error("cases and --list cannot be combined with arguments after --")
    return args, arguments


def run(context, argv):
    args, arguments = parse_args(argv)
    if os.environ.get(nested.ENVIRONMENT):
        raise RuntimeError("The kernel selftests always run nested. Omit --nested.")
    binary = find_binary(context.target, args.binary)
    if binary is None:
        return 0
    cases = [] if arguments else choose(list_cases(binary), args.cases)
    if args.list:
        print("\n".join(cases))
        return 0
    kernel = str(args.kernel.resolve()) if args.kernel else None
    if kernel and not os.path.isfile(kernel):
        raise RuntimeError(f"No kernel image at {kernel}")
    command = str(nested.stand_in(binary, SYSTEM, args.vmm, kernel=kernel, cmdline=CMDLINE))
    directory = (args.output or context.target / "results" / (
        time.strftime("%Y%m%d-%H%M%S") + "-kselftest-" + uuid.uuid4().hex[:8])).resolve()
    directory.mkdir(parents=True)
    count = f"{len(cases) * args.repeat} " if cases else ""
    print(f"Running {count}kernel selftests against {args.vmm}\n", flush=True)
    report = Report(len(cases) * args.repeat, quiet=args.console)
    try:
        for iteration in range(1, args.repeat + 1):
            run_cases(command, cases, arguments, directory, args, report, iteration)
            if report.status == 2:
                break
    except KeyboardInterrupt:
        report.infra("Interrupted")
    finally:
        (directory / "results.json").write_text(json.dumps({
            "suite": "MSHV kselftest", "status": report.status, "host": host_metadata(),
            "binary": binary, "binary_sha256": sha256(Path(binary)), "kernel": kernel,
            "arguments": arguments, "cases": report.cases, "kernel_problems": report.problems,
        }, indent=2) + "\n")
    report.summary()
    print(f"\nResults: {directory}")
    return report.status


def main(context, argv):
    process.install_termination_as_interrupt()
    try:
        return run(context, argv)
    except (OSError, RuntimeError, ValueError, KeyError, subprocess.SubprocessError) as error:
        print(f"[INFRA] {error}", file=sys.stderr)
        return 2


def build_main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--source", required=True, help="Kernel source tree")
    args = parser.parse_args()
    if not args.source.strip() or not (Path(args.source) / "Makefile").is_file():
        parser.error("Set MSHV_SOURCE to the kernel source directory")
    from .build import create_build
    try:
        build(create_build(ROOT).context().target, args.source)
    except (OSError, RuntimeError, subprocess.SubprocessError) as error:
        parser.exit(2, f"Kernel selftest build failed: {error}\n")


if __name__ == "__main__":
    build_main()
