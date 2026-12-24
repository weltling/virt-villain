/* SPDX-License-Identifier: Apache-2.0 */
/*
 * I0212: A detached device stops accessing the domain at once.
 *
 * Submit block reads and detach the device while they run. Spec 5.13.6.4.2:
 * the device MUST ensure that after being detached from a domain, the
 * endpoint cannot access any mapping from that domain. The driver may reuse
 * the pages as soon as DETACH completes, so a write that arrives later
 * corrupts memory. The pages are filled again after DETACH and must keep
 * that content.
 */
#include "virtio/iommu_dma_helpers.h"

#define ROUNDS 100
#define SETTLE_US 3000

static test_result_t check(struct iommu_dma *ctx, struct iommu_blk *blk)
{
    unsigned requests = blk->ring->size / 3;
    uint64_t iova;
    VV_TRY(iommu_dma_window(ctx, requests, &iova));
    uint8_t **page = rig_alloc_pages(1);
    for (unsigned i = 0; i < requests; i++)
        page[i] = iommu_dma_page();
    uint16_t *heads = rig_alloc_pages(1);
    for (unsigned round = 0; round < ROUNDS; round++) {
        VV_TRY(iommu_dma_attach(ctx));
        VV_TRY(iommu_blk_identity(ctx, blk));
        for (unsigned i = 0; i < requests; i++) {
            VV_TRY(iommu_dma_map(ctx, iova + i * PAGE_SIZE, rig_virt_to_phys(page[i]),
                                 IOMMU_DMA_RW));
            vv_desc(blk->ring, 3 * i, blk->header, sizeof(*blk->header), VRING_DESC_F_NEXT,
                    3 * i + 1);
            vring_raw_set_desc(blk->ring, 3 * i + 1, iova + i * PAGE_SIZE, PAGE_SIZE,
                               VRING_DESC_F_NEXT | VRING_DESC_F_WRITE, 3 * i + 2);
            vv_desc(blk->ring, 3 * i + 2, blk->status + i, 1, VRING_DESC_F_WRITE, 0);
            heads[i] = 3 * i;
        }
        uint16_t previous = blk->ring->used->idx;
        vring_submit_batch(blk->ring, heads, requests);
        virtio_pci_kick(blk->dev, blk->ring->queue);
        VV_TRY(iommu_dma_detach(ctx, ctx->endpoint, IOMMU_DMA_DOMAIN));

        for (unsigned i = 0; i < requests; i++)
            memset(page[i], IOMMU_DMA_FILL, PAGE_SIZE);
        __sync_synchronize();
        usleep(SETTLE_US);
        for (unsigned i = 0; i < requests; i++)
            if (!iommu_dma_untouched(page[i]))
                TFAIL("request %u wrote a page after DETACH completed in round %u", i,
                      round);
        /* The queue may stop for good once it loses its mappings. */
        for (int i = 0; i < 100 && (uint16_t)(blk->ring->used->idx - previous) < requests; i++)
            usleep(1000);
        if ((uint16_t)(blk->ring->used->idx - previous) < requests)
            break;
    }
    return TEST_PASS;
}

static test_result_t test_detach_in_flight(struct virtio_dev *dev, struct vring *ring)
{
    struct iommu_dma ctx;
    test_result_t result = iommu_dma_open(&ctx, dev);
    if (result == TEST_PASS) {
        struct iommu_blk blk = iommu_blk_setup(dev, ring);
        result = check(&ctx, &blk);
    }
    return iommu_dma_close(&ctx, result);
}

REGISTER_TEST(I0212, VIRTIO_PCI_DEVICE_BLK, test_detach_in_flight,
              "A detached device stops accessing the domain",
              VIRTIO_SPEC_V1_3, "5.13.6.4.2");
