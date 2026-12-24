/* SPDX-License-Identifier: Apache-2.0 */
/*
 * I0211: The VMM survives rings that vanish under a running queue.
 *
 * Unmap each page that a block request needs, submit a request and map the
 * page again. The spec does not define what the block device does then, so
 * only the later state counts: the IOMMU must still answer, and after a
 * device reset, spec 2.4, the block device must read data again.
 */
#include "virtio/iommu_dma_helpers.h"

#define ROUNDS 8

static test_result_t check(struct iommu_dma *ctx, struct iommu_blk *blk)
{
    uint64_t iova;
    VV_TRY(iommu_dma_window(ctx, 1, &iova));
    uint8_t *page = iommu_dma_page();
    VV_TRY(iommu_dma_attach(ctx));
    VV_TRY(iommu_blk_identity(ctx, blk));
    VV_TRY(iommu_dma_map(ctx, iova, rig_virt_to_phys(page), IOMMU_DMA_RW));
    if (!iommu_blk_read(blk, 0, iova, 512))
        TFAIL("read through mapped rings failed");

    void *pages[] = {blk->ring->desc, blk->ring->avail, blk->ring->used, blk->header,
                     blk->status};
    vring_raw_set_desc(blk->ring, 1, iova, 512, VRING_DESC_F_NEXT | VRING_DESC_F_WRITE, 2);
    for (unsigned round = 0; round < ROUNDS; round++)
        for (unsigned i = 0; i < sizeof(pages) / sizeof(pages[0]); i++) {
            VV_TRY(iommu_dma_unmap(ctx, rig_virt_to_phys(pages[i])));
            vring_submit(blk->ring, 0);
            virtio_pci_kick(blk->dev, blk->ring->queue);
            usleep(1000);
            VV_TRY(iommu_dma_identity(ctx, pages[i]));
            vring_submit(blk->ring, 0);
            virtio_pci_kick(blk->dev, blk->ring->queue);
        }

    if (virtio_pci_init(blk->dev) < 0)
        TFAIL("the block device does not reset after its rings vanished");
    struct vring ring;
    vring_alloc(&ring, blk->ring->size);
    VV_TRY(iommu_dma_identity(ctx, ring.desc));
    VV_TRY(iommu_dma_identity(ctx, ring.avail));
    VV_TRY(iommu_dma_identity(ctx, ring.used));
    vring_attach(blk->dev, &ring, blk->ring->queue);
    blk->ring = &ring;
    blk->dev->common->device_status |= VIRTIO_STATUS_DRIVER_OK;
    __sync_synchronize();
    memset(page, IOMMU_DMA_FILL, PAGE_SIZE);
    if (!iommu_blk_read(blk, 0, iova, 512) || iommu_dma_untouched(page))
        TFAIL("the block device does not work after its rings vanished and a reset");
    return TEST_PASS;
}

static test_result_t test_unmap_live_rings(struct virtio_dev *dev, struct vring *ring)
{
    struct iommu_dma ctx;
    test_result_t result = iommu_dma_open(&ctx, dev);
    if (result == TEST_PASS) {
        struct iommu_blk blk = iommu_blk_setup(dev, ring);
        result = check(&ctx, &blk);
    }
    return iommu_dma_close(&ctx, result);
}

REGISTER_TEST(I0211, VIRTIO_PCI_DEVICE_BLK, test_unmap_live_rings,
              "Rings that vanish under a running queue",
              VIRTIO_SPEC_V1_3, "2.4");
