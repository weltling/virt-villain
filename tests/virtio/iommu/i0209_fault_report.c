/* SPDX-License-Identifier: Apache-2.0 */
/*
 * I0209: A fault report on the event queue is well formed.
 *
 * Let the block device access an IOVA without a mapping and wait for a
 * report. Spec 5.13.6.9: the device can report faults, so the test skips
 * without a report. A report must name a defined reason. Spec 5.13.6.9.2:
 * the device SHOULD clear reserved fields and undefined flags and write a
 * valid endpoint, and the address is optional. A violation is REJECT. A
 * device that offers MMIO mappings may also flag an execute access.
 */
#include "virtio/iommu_dma_helpers.h"

#define REPORT_WAIT_MS 500
#define FAULT_REASON_MAX 2
#define FAULT_FLAGS_DEFINED 0x107u

static test_result_t check(struct iommu_dma *ctx, struct iommu_blk *blk)
{
    struct vring *events = &ctx->events;
    if (!events->desc)
        TSKIP("virtio-iommu has no event queue");
    struct virtio_iommu_fault *fault = rig_alloc_pages(1);
    memset(fault, 0xff, sizeof(*fault));
    vv_desc(events, 0, fault, sizeof(*fault), VRING_DESC_F_WRITE, 0);
    vring_submit(events, 0);
    virtio_pci_kick(&ctx->iommu, events->queue);

    uint64_t iova;
    VV_TRY(iommu_dma_window(ctx, 1, &iova));
    VV_TRY(iommu_dma_attach(ctx));
    VV_TRY(iommu_blk_identity(ctx, blk));
    iommu_blk_read(blk, 0, iova, 512);
    int reported = 0;
    for (int i = 0; i < REPORT_WAIT_MS && !reported; i++) {
        __sync_synchronize();
        reported = events->used->idx != 0;
        usleep(1000);
    }
    if (!reported)
        TSKIP("the device did not report the fault");
    printf("vv-note reason %u flags 0x%x endpoint 0x%x address 0x%llx\n", fault->reason,
           fault->flags, fault->endpoint, (unsigned long long)fault->address);
    if (events->used->ring[0].len < sizeof(*fault))
        TREJECT("the report has %u of %zu bytes", events->used->ring[0].len, sizeof(*fault));
    if (fault->reason > FAULT_REASON_MAX)
        TFAIL("undefined fault reason %u", fault->reason);
    if (fault->reserved[0] | fault->reserved[1] | fault->reserved[2])
        TREJECT("reserved bytes of the report are not zero");
    if (fault->flags & ~FAULT_FLAGS_DEFINED)
        TREJECT("undefined flags 0x%x", fault->flags & ~FAULT_FLAGS_DEFINED);
    if (fault->endpoint != ctx->endpoint)
        TREJECT("endpoint 0x%x instead of 0x%x", fault->endpoint, ctx->endpoint);
    if ((fault->flags & VIRTIO_IOMMU_FAULT_F_ADDRESS) &&
        (fault->address < iova || fault->address >= iova + 512))
        TFAIL("address 0x%llx is outside the access at 0x%llx",
              (unsigned long long)fault->address, (unsigned long long)iova);
    return TEST_PASS;
}

static test_result_t test_fault_report(struct virtio_dev *dev, struct vring *ring)
{
    struct iommu_dma ctx;
    test_result_t result = iommu_dma_open(&ctx, dev);
    if (result == TEST_PASS) {
        struct iommu_blk blk = iommu_blk_setup(dev, ring);
        result = check(&ctx, &blk);
    }
    return iommu_dma_close(&ctx, result);
}

REGISTER_TEST(I0209, VIRTIO_PCI_DEVICE_BLK, test_fault_report,
              "A fault report on the event queue is well formed",
              VIRTIO_SPEC_V1_3, "5.13.6.9.2");
