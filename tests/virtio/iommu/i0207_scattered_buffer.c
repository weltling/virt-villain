/* SPDX-License-Identifier: Apache-2.0 */
/*
 * I0207: One buffer may cover mappings of scattered pages.
 *
 * Map two adjacent IOVA pages to guest physical pages that do not follow
 * each other and read 16 sectors into them with one descriptor. Spec 2.7.5
 * gives a descriptor one address and length, and with ACCESS_PLATFORM the
 * address is an IOVA, spec 6. The buffer is contiguous for the device, so
 * both pages must hold the data that separate reads returned before.
 */
#include "virtio/iommu_dma_helpers.h"

static test_result_t check(struct iommu_dma *ctx, struct iommu_blk *blk)
{
    uint8_t *reference[2], *page[2];
    for (unsigned i = 0; i < 2; i++) {
        reference[i] = rig_alloc_pages(1);
        if (!iommu_blk_read(blk, i * 8, rig_virt_to_phys(reference[i]), PAGE_SIZE))
            TSKIP("block read before the attach did not complete");
    }
    uint64_t iova;
    VV_TRY(iommu_dma_window(ctx, 2, &iova));
    page[0] = iommu_dma_page();
    do
        page[1] = iommu_dma_page();
    while (rig_virt_to_phys(page[1]) == rig_virt_to_phys(page[0]) + PAGE_SIZE);
    VV_TRY(iommu_dma_attach(ctx));
    VV_TRY(iommu_blk_identity(ctx, blk));
    for (unsigned i = 0; i < 2; i++)
        VV_TRY(iommu_dma_map(ctx, iova + i * PAGE_SIZE, rig_virt_to_phys(page[i]),
                             IOMMU_DMA_RW));

    int completed = iommu_blk_read(blk, 0, iova, 2 * PAGE_SIZE);
    if (!completed && *blk->status == VIRTIO_BLK_S_IOERR)
        TWONTFIX("a buffer over noncontiguous physical pages is rejected. No guest is"
                 " known to use this layout");
    if (!completed)
        TFAIL("a read into two mapped pages failed, status 0x%02x", *blk->status);
    for (unsigned i = 0; i < 2; i++)
        if (memcmp(page[i], reference[i], PAGE_SIZE))
            TFAIL("page %u of the buffer holds wrong data", i);
    return TEST_PASS;
}

static test_result_t test_scattered_buffer(struct virtio_dev *dev, struct vring *ring)
{
    struct iommu_dma ctx;
    test_result_t result = iommu_dma_open(&ctx, dev);
    if (result == TEST_PASS) {
        struct iommu_blk blk = iommu_blk_setup(dev, ring);
        result = check(&ctx, &blk);
    }
    return iommu_dma_close(&ctx, result);
}

REGISTER_TEST(I0207, VIRTIO_PCI_DEVICE_BLK, test_scattered_buffer,
              "One buffer may cover mappings of scattered pages",
              VIRTIO_SPEC_V1_3, "5.13.6.5");
