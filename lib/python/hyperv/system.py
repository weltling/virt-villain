# SPDX-License-Identifier: Apache-2.0
"""Hyper-V with a Linux root partition as a system for nested runs."""

import os
from pathlib import Path

from rig.nested import System
from rig.vmm import OpenVmm
from . import boot

ROOT = Path(__file__).resolve().parents[3]


def mshv(kernel=None, cmdline="loglevel=4"):
    """Return the system whose Linux root offers /dev/mshv."""
    from mshv.build import create_build

    inputs = boot.BootInputs(create_build(ROOT).context())
    kernel = kernel or inputs.kernel_image
    if kernel is None or not os.path.isfile(kernel):
        raise RuntimeError("No kernel for nested MSHV. Build it with make mshv-kernel "
                           "MSHV_SOURCE=PATH.")
    esp = inputs.esp(None)
    return System(
        name="mshv", hypervisor="mshv", device="/dev/mshv", kernel=Path(kernel),
        firmware=inputs.openvmm_firmware(None), files=boot.files(esp), checks=boot.checks(esp),
        cmdline=cmdline, before_linux=boot.chainload("rig-nested"),
        # Hyper-V expects PCI configuration space on segment 0 to use I/O ports.
        carrier_arguments={OpenVmm.name: ("--pcie-root-complex", "rc0,segment=1")})


def systems():
    return {"mshv": mshv}
