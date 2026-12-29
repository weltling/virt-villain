#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0
"""Build, selection and results of the MSHV selftests of a kernel tree."""

from contextlib import redirect_stderr, redirect_stdout
import io
import json
from pathlib import Path
import subprocess
import sys
import tempfile
import textwrap
import types
import unittest
from unittest.mock import patch

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "lib/python"))
from mshv import kselftest  # noqa: E402

LIST = (
    "# FIXTURE            VARIANT                   TEST\n"
    "global                                         layout\n"
    "                                               constants\n"
    + "-" * 80 + "\n"
    "mshv_page_tracking_long small                     read\n"
    "                     large                     write\n")

# Stands for the selftest program. It takes the options of the real harness.
PROGRAM = """
import os, sys, time
if sys.argv[1:] == ["-l"]:
    sys.stderr.write(LIST)
    sys.exit(4)
names = [name for name in CASES if name in sys.argv or "-r" not in sys.argv]
print(f"TAP version 13\\n1..{len(names)}", flush=True)
kernel = open(os.environ["RIG_NESTED_LOGS"] + "/console.log", "w")
for number, name in enumerate(names, 1):
    print(f"#  RUN           {name} ...", flush=True)
    print(f"[ 1.0] rig-nested: #  RUN           {name} ...", file=kernel, flush=True)
    result = CASES[name]
    if result == "hang":
        time.sleep(60)
    if result == "crash":
        print("rig-nested: The carrier ended\\nnoise", file=sys.stderr)
        sys.exit(125)
    if result == "warn":
        print("[ 1.1] WARNING: CPU: 0 at mshv.c:1", file=kernel, flush=True)
    if result == "not ok":
        print(f"# mshv.c:7:{name.split('.')[-1]}:Expected 1", file=sys.stderr, flush=True)
    print("not ok" if result == "not ok" else "ok", number,
          name + (f" # {result}" if result[0] in "SX" else ""), flush=True)
"""


class ListTests(unittest.TestCase):
    def test_cases_of_every_variant_are_listed(self):
        self.assertEqual(kselftest.parse_list(LIST), [
            "global.layout", "global.constants",
            "mshv_page_tracking_long.small.read", "mshv_page_tracking_long.small.write",
            "mshv_page_tracking_long.large.read", "mshv_page_tracking_long.large.write"])

    def test_names_groups_and_patterns_select_cases_in_their_own_order(self):
        cases = ["a.one", "a.two", "ab.one"]
        for wanted, expected in (([], cases), (["a"], cases[:2]), (["ab.one", "a.one"],
                                 ["a.one", "ab.one"]), (["*.one"], ["a.one", "ab.one"])):
            with self.subTest(wanted=wanted):
                self.assertEqual(kselftest.choose(cases, wanted), expected)
        with self.assertRaisesRegex(RuntimeError, "missing"):
            kselftest.choose(cases, ["a", "missing"])


class OutputTests(unittest.TestCase):
    def test_diagnostics_read_before_the_start_of_their_case_stay_with_it(self):
        boot = kselftest.Boot()
        for line in ("1..3", "#  RUN           mshv.first ...", "ok 1 mshv.first"):
            boot.output(line)
        # stderr of both later cases arrives before the stdout that starts them.
        for line in ("#      SKIP      no device", "# mshv.c:7:bad:Expected 1",
                     "# bad: Test terminated by assertion"):
            boot.diagnostic(line, "mshv.first")
        for line in ("#  RUN           mshv.off ...", "ok 2 mshv.off # SKIP no device",
                     "#  RUN           mshv.bad ...", "not ok 3 mshv.bad"):
            boot.output(line)
        self.assertEqual(boot.details, {
            "mshv.first": [], "mshv.off": [],
            "mshv.bad": ["mshv.c:7:bad:Expected 1", "bad: Test terminated by assertion"]})
        self.assertEqual(boot.results["mshv.off"], ("SKIP", "no device"))


class BuildTests(unittest.TestCase):
    def setUp(self):
        temporary = tempfile.TemporaryDirectory()
        self.addCleanup(temporary.cleanup)
        self.work = Path(temporary.name)
        self.source, self.target = self.work / "linux", self.work / "target"
        self.source.mkdir()
        (self.source / "Makefile").write_text(
            "headers:\n\tmkdir -p $(O)/usr/include && echo tree > $(O)/usr/include/mark\n")

    def build(self):
        with redirect_stdout(io.StringIO()):
            kselftest.build(self.target, self.source)
        return json.loads((self.target / "kselftest/kselftest.json").read_text())

    def add_selftests(self, recipe):
        directory = self.source / kselftest.SOURCE
        directory.mkdir(parents=True)
        (directory / "Makefile").write_text(f"all:\n\t{recipe}\n")

    def test_a_tree_without_selftests_removes_the_ones_of_another_tree(self):
        self.add_selftests("cp $(word 2,$(KHDR_INCLUDES))/mark $(OUTPUT)/mshv")
        binary = Path(self.build()["binary"])
        # The program is built with the headers of the same tree.
        self.assertEqual(binary.read_text(), "tree\n")
        (self.source / kselftest.SOURCE / "Makefile").unlink()
        self.assertIsNone(self.build()["binary"])
        self.assertFalse(binary.exists())

    def test_a_failed_build_is_not_a_tree_without_selftests(self):
        self.add_selftests("exit 1")
        with self.assertRaises(subprocess.CalledProcessError):
            self.build()
        self.assertFalse((self.target / "kselftest/kselftest.json").exists())


class RunTests(unittest.TestCase):
    def setUp(self):
        temporary = tempfile.TemporaryDirectory()
        self.addCleanup(temporary.cleanup)
        self.work = Path(temporary.name)
        self.context = types.SimpleNamespace(target=self.work)

    def run_program(self, results, *arguments):
        """Run a fake program on the host. Return status, output and results.json."""
        cases = {f"mshv.{name}": result for name, result in results.items()}
        names = "".join(f"{'mshv' if not index else '':<20} {'':<25} {name}\n"
                        for index, name in enumerate(results))
        program = self.work / "program"
        program.write_text(f"#!{sys.executable}\nLIST = {names!r}\nCASES = {cases!r}\n"
                           + textwrap.dedent(PROGRAM))
        program.chmod(0o755)
        output = io.StringIO()
        with patch.object(kselftest.nested, "stand_in", return_value=program), \
             patch.dict(kselftest.os.environ), redirect_stdout(output):
            kselftest.os.environ.pop("RIG_NESTED", None)
            status = kselftest.main(self.context, [
                "--binary", str(program), "--output", str(self.work / "out"), *arguments])
        report = json.loads((self.work / "out/results.json").read_text())
        return status, output.getvalue(), report

    def statuses(self, report):
        return {case["name"].partition(".")[2]: case["status"] for case in report["cases"]}

    def test_results_keep_the_reasons_of_the_program(self):
        status, output, report = self.run_program(
            {"good": "ok", "bad": "not ok", "off": "SKIP no device", "known": "XFAIL later"})
        self.assertEqual(status, 1)
        self.assertEqual(self.statuses(report), {
            "good": "PASS", "bad": "FAIL", "off": "SKIP", "known": "XFAIL"})
        self.assertIn("mshv.c:7:bad:Expected 1", output)
        self.assertIn("no device", output)

    def test_passed_and_skipped_cases_are_a_success(self):
        self.assertEqual(self.run_program({"good": "ok", "off": "SKIP no device"})[0], 0)

    def test_cases_behind_one_that_ends_the_system_run_in_a_new_one(self):
        for result, reason in (("hang", "No output"), ("crash", "The carrier ended")):
            with self.subTest(result=result):
                self.setUp()
                status, _, report = self.run_program(
                    {"first": "ok", "bad": result, "last": "ok"}, "--timeout", "1")
                self.assertEqual(status, 1)
                self.assertEqual(self.statuses(report),
                                 {"first": "PASS", "bad": "FAIL", "last": "PASS"})
                self.assertIn(reason, report["cases"][1]["reason"])

    def test_a_kernel_warning_fails_the_run_and_names_the_case(self):
        status, _, report = self.run_program({"good": "ok", "odd": "warn", "last": "ok"})
        self.assertEqual(status, 1)
        self.assertEqual(set(self.statuses(report).values()), {"PASS"})
        self.assertEqual(report["kernel_problems"], [
            {"message": "WARNING: CPU: 0 at mshv.c:1", "case": "mshv.odd"}])

    def test_arguments_behind_the_separator_reach_the_program(self):
        _, _, report = self.run_program({"one": "ok", "two": "ok"}, "--", "-r", "mshv.two")
        self.assertEqual(self.statuses(report), {"two": "PASS"})

    def test_a_kernel_tree_without_selftests_is_a_skip_and_no_build_an_error(self):
        errors, output = io.StringIO(), io.StringIO()
        with redirect_stderr(errors), redirect_stdout(output):
            self.assertEqual(kselftest.main(self.context, []), 2)
            (self.work / "kselftest").mkdir()
            (self.work / "kselftest/kselftest.json").write_text(
                '{"source": "/linux", "binary": null}')
            self.assertEqual(kselftest.main(self.context, []), 0)
        self.assertIn("make mshv-kselftest", errors.getvalue())
        self.assertIn("/linux has no MSHV selftests", output.getvalue())


if __name__ == "__main__":
    unittest.main()
