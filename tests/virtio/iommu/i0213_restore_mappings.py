# SPDX-License-Identifier: Apache-2.0
"""I0213 sidecar. Saves and restores a VM whose block device uses virtio-iommu."""

from rig.lifecycle import wait_phase
from virtio.lifecycle import ready, restore

SUPPORTED_BACKENDS = ("ch", "qemu")
REQUIRED_TOOLS = {"ch": ("ch-remote",)}


def vmm_config():
    return {"opts": {"vm_snapshot": True, "fuzz_device": "blk", "blk_iommu_platform": True}}


def run(ctx):
    ready(ctx)
    if wait_phase(ctx, "vv-iommu-snapshot-ready"):
        restore(ctx, "vv-iommu-saved", "vv-iommu-snapshot-mutated", "vv-iommu-restored",
                name="vv-iommu")
