# SPDX-License-Identifier: Apache-2.0
"""PCIE0070 sidecar. Saves the VM, restores it and then presses the power button."""

from machine.save_restore import (  # noqa: F401
    REQUIRED_TOOLS, SUPPORTED_BACKENDS, launch, run)
