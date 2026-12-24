/* SPDX-License-Identifier: Apache-2.0 */
/*
 * I0208: A mapping that moves to another page takes effect.
 *
 * Read through an IOVA, unmap it and map it to another page. Spec 5.13.6.6:
 * UNMAP removes the mapping, so the next read must reach the new page and
 * leave the old one alone. A device that keeps a stale translation writes
 * memory that the driver may already use for something else.
 */
#include "virtio/iommu_dma_helpers.h"

#define ROUNDS 16

static test_result_t check(struct iommu_dma *ctx, struct iommu_blk *blk)
{
    uint64_t iova;
    VV_TRY(iommu_dma_window(ctx, 1, &iova));
    uint8_t *page[2] = {iommu_dma_page(), iommu_dma_page()};
    VV_TRY(iommu_dma_attach(ctx));
    VV_TRY(iommu_blk_identity(ctx, blk));
    for (unsigned round = 0; round < ROUNDS; round++) {
        uint8_t *mapped = page[round % 2], *stale = page[(round + 1) % 2];
        memset(mapped, IOMMU_DMA_FILL, PAGE_SIZE);
        memset(stale, IOMMU_DMA_FILL, PAGE_SIZE);
        VV_TRY(iommu_dma_map(ctx, iova, rig_virt_to_phys(mapped), IOMMU_DMA_RW));
        int completed = iommu_blk_read(blk, 0, iova, 512);
        if (!iommu_dma_untouched(stale))
            TFAIL("DMA reached the previous page of the IOVA in round %u", round);
        if (!completed || iommu_dma_untouched(mapped))
            TFAIL("DMA did not reach the new page of the IOVA in round %u", round);
        VV_TRY(iommu_dma_unmap(ctx, iova));
    }
    return TEST_PASS;
}

static test_result_t test_remap_page(struct virtio_dev *dev, struct vring *ring)
{
    struct iommu_dma ctx;
    test_result_t result = iommu_dma_open(&ctx, dev);
    if (result == TEST_PASS) {
        struct iommu_blk blk = iommu_blk_setup(dev, ring);
        result = check(&ctx, &blk);
    }
    return iommu_dma_close(&ctx, result);
}

REGISTER_TEST(I0208, VIRTIO_PCI_DEVICE_BLK, test_remap_page,
              "A mapping that moves to another page takes effect",
              VIRTIO_SPEC_V1_3, "5.13.6.6");
