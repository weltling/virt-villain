# SPDX-License-Identifier: Apache-2.0
"""Optional host and executable metadata for measurement reports."""

import os
import platform
import shutil
import subprocess

from rig import artifacts


def get_version(path):
    """Return the first version line or None if the executable is unavailable."""
    try:
        result = subprocess.run(
            [path, "--version"], capture_output=True, text=True, timeout=5)
    except (OSError, subprocess.TimeoutExpired):
        return None
    text = result.stdout.strip()
    if text:
        return text.splitlines()[0]
    if result.returncode != 0:
        return None
    text = result.stderr.strip()
    return text.splitlines()[0] if text else None


def get_binary_sha256(path):
    """Return the executable SHA256 or None if it cannot be read."""
    try:
        return artifacts.sha256(shutil.which(path) or path)
    except OSError:
        return None


def get_processor_model():
    """Read the processor model with a portable platform fallback."""
    try:
        with open("/proc/cpuinfo", encoding="utf-8") as cpuinfo:
            for line in cpuinfo:
                name, separator, value = line.partition(":")
                if separator and name.strip() in {"model name", "Hardware"}:
                    return value.strip()
    except OSError:
        pass
    return platform.processor() or None


def get_virtualization():
    """Return the hypervisor that this host runs on, "none" on hardware or None if unknown.

    Linux as the root partition of Hyper-V sees a hypervisor on hardware as
    well, so the answer stays open there.
    """
    if os.path.exists("/dev/mshv"):
        return None
    try:
        # The exit status is nonzero for "none".
        name = subprocess.run(["systemd-detect-virt", "--vm"], capture_output=True,
                              text=True, timeout=5).stdout.strip()
        if name:
            return name
    except (OSError, subprocess.TimeoutExpired):
        pass
    if platform.machine() == "x86_64":
        try:
            with open("/proc/cpuinfo", encoding="utf-8") as cpuinfo:
                for line in cpuinfo:
                    if line.startswith("flags"):
                        return "vm" if "hypervisor" in line.split() else "none"
        except OSError:
            pass
    return None


def host_metadata(*, processor=None):
    """Return host architecture and operating system metadata."""
    return {
        "machine": platform.machine(),
        "system": platform.system(),
        "kernel": platform.release(),
        "processor": (processor or get_processor_model)(),
        "virtualization": get_virtualization(),
    }
