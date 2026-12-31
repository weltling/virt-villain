# SPDX-License-Identifier: Apache-2.0
"""PCIE0072 sidecar. Adds the e1000e device of QEMU, which has MSI and MSI-X."""

SUPPORTED_BACKENDS = ("qemu",)


def launch(command, backend, workspace):
    return command + ["-device", "e1000e"]
