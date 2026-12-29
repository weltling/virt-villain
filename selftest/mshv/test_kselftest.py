#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0
"""Build of the MSHV selftests of a kernel tree."""

from contextlib import redirect_stdout
import io
import json
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "lib/python"))
from mshv import kselftest  # noqa: E402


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


if __name__ == "__main__":
    unittest.main()
