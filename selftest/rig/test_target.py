#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0
"""Platform detection and test requirements."""

from pathlib import Path
import sys
import types
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "lib/python"))
from rig import target  # noqa: E402
from rig.target import Needs, Target  # noqa: E402


class TargetTests(unittest.TestCase):
    def test_detection_uses_linux_names_and_keeps_unknown_facts_open(self):
        for machine, arch in (("x86_64", "x86_64"), ("arm64", "aarch64"), ("AMD64", "x86_64")):
            with self.subTest(machine=machine), \
                 patch.object(target, "hypervisor", return_value=None), \
                 patch.object(target.platform, "machine", return_value=machine):
                self.assertEqual(target.detect("/vmm/openvmm"), Target(arch, "openvmm"))
                self.assertEqual(target.detect("/vmm/renamed"), Target(arch, None))
                self.assertEqual(target.detect(), Target(arch, None))

    def test_the_hypervisor_is_known_only_when_the_vmm_has_no_choice(self):
        for usable, expected in ((["/dev/kvm"], "kvm"), (["/dev/mshv"], "mshv"),
                                 (["/dev/kvm", "/dev/mshv"], None), ([], None)):
            with self.subTest(usable=usable), patch.dict(target.os.environ), \
                 patch.object(target.os, "access", side_effect=lambda path, _: path in usable):
                target.os.environ.pop(target.nested.ENVIRONMENT, None)
                self.assertEqual(target.detect().hypervisor, expected)

    def test_a_nested_run_uses_the_hypervisor_of_its_system(self):
        system = types.SimpleNamespace(hypervisor="mshv")
        with patch.dict(target.os.environ, {target.nested.ENVIRONMENT: "inner"}), \
             patch.object(target.nested, "systems", return_value={"inner": lambda: system}), \
             patch.object(target.os, "access", side_effect=lambda path, _: path == "/dev/kvm"):
            self.assertEqual(target.detect().hypervisor, "mshv")
            self.assertEqual(Needs(hypervisor=("kvm",)).unmet(target.detect()), "requires kvm")

    def test_only_a_known_mismatch_is_unmet(self):
        needs = Needs(arch=("x86_64",), vmm=("openvmm", "qemu"))
        self.assertIsNone(needs.unmet(Target("x86_64", "qemu")))
        self.assertIsNone(needs.unmet(Target("x86_64", None)))
        self.assertIsNone(needs.unmet(Target()))
        self.assertIsNone(Needs().unmet(Target("aarch64", "ch")))
        self.assertEqual(needs.unmet(Target("aarch64", "qemu")), "requires x86_64")
        self.assertEqual(needs.unmet(Target("x86_64", "ch")), "requires openvmm or qemu")


if __name__ == "__main__":
    unittest.main()
