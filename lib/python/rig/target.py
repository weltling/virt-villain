# SPDX-License-Identifier: Apache-2.0
"""The platform that a run targets and the requirements of tests on it."""

from dataclasses import dataclass, fields
import os
import platform
from typing import Optional

from rig import nested, vmm

HYPERVISORS = {"kvm": "/dev/kvm", "mshv": "/dev/mshv"}


def host_arch():
    """Return the host architecture by its Linux name."""
    arch = platform.machine()
    return {"arm64": "aarch64", "amd64": "x86_64"}.get(arch.lower(), arch)


def hypervisor():
    """Return the hypervisor that a VMM of this run uses, or None if that is open.

    A nested run uses the one of its system. A host that offers several leaves
    the choice to the VMM.
    """
    system = os.environ.get(nested.ENVIRONMENT)
    if system:
        return nested.systems()[system]().hypervisor
    offered = [name for name, device in HYPERVISORS.items()
               if os.access(device, os.R_OK | os.W_OK)]
    return offered[0] if len(offered) == 1 else None


@dataclass(frozen=True)
class Target:
    """What a run targets. A fact that is unknown is None."""

    arch: Optional[str] = None
    vmm: Optional[str] = None
    hypervisor: Optional[str] = None


def detect(binary=None):
    """Return the target of a run on this host with the VMM executable binary."""
    return Target(arch=host_arch(), vmm=vmm.detect(str(binary)) if binary else None,
                  hypervisor=hypervisor())


@dataclass(frozen=True)
class Needs:
    """Accepted values per fact. An empty tuple accepts every value."""

    arch: tuple = ()
    vmm: tuple = ()
    hypervisor: tuple = ()

    def unmet(self, target):
        """Return why target does not fit, or None. Unknown facts always fit."""
        for fact in fields(self):
            accepted, actual = getattr(self, fact.name), getattr(target, fact.name)
            if accepted and actual is not None and actual not in accepted:
                return f"requires {' or '.join(accepted)}"
        return None
