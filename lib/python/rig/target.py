# SPDX-License-Identifier: Apache-2.0
"""The platform that a run targets and the requirements of tests on it."""

from dataclasses import dataclass
import platform
from typing import Optional

from rig import vmm


def host_arch():
    """Return the host architecture by its Linux name."""
    arch = platform.machine()
    return {"arm64": "aarch64", "amd64": "x86_64"}.get(arch.lower(), arch)


@dataclass(frozen=True)
class Target:
    """What a run targets. A fact that is unknown is None."""

    arch: Optional[str] = None
    vmm: Optional[str] = None


def detect(binary=None):
    """Return the target of a run on this host with the VMM executable binary."""
    return Target(arch=host_arch(), vmm=vmm.detect(str(binary)) if binary else None)


@dataclass(frozen=True)
class Needs:
    """Accepted values per fact. An empty tuple accepts every value."""

    arch: tuple = ()
    vmm: tuple = ()

    def unmet(self, target):
        """Return why target does not fit, or None. Unknown facts always fit."""
        for fact in ("arch", "vmm"):
            accepted, actual = getattr(self, fact), getattr(target, fact)
            if accepted and actual is not None and actual not in accepted:
                return f"requires {' or '.join(accepted)}"
        return None
