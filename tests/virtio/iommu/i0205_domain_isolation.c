/* SPDX-License-Identifier: Apache-2.0 */
/*
 * I0205: Two devices in different domains use their own mappings.
 *
 * Attach a block and an RNG device to separate domains and map one IOVA to
 * a different page in each. Spec 5.13.6.3 and 5.13.6.5: a mapping belongs to
 * a domain, so each device must reach the page of its own domain and leave
 * the other page alone. An IOVA that only the block domain maps must not
 * work for the RNG device. That is REJECT, since the spec gives no MUST for
 * an unmapped access.
 */
#include "virtio/iommu_dma_helpers.h"

#define RNG_DOMAIN 2

static test_result_t check(struct iommu_dma *ctx, struct iommu_blk *blk,
                           struct iommu_rng *rng)
{
    uint64_t iova;
    VV_TRY(iommu_dma_window(ctx, 2, &iova));
    uint8_t *blk_page = iommu_dma_page(), *rng_page = iommu_dma_page();
    uint8_t *guard = iommu_dma_page();
    VV_TRY(iommu_dma_attach(ctx));
    VV_TRY(iommu_dma_attach_to(ctx, rng->endpoint, RNG_DOMAIN));
    VV_TRY(iommu_blk_identity(ctx, blk));
    VV_TRY(iommu_rng_identity(ctx, rng, RNG_DOMAIN));
    VV_TRY(iommu_dma_map(ctx, iova, rig_virt_to_phys(blk_page), IOMMU_DMA_RW));
    VV_TRY(iommu_dma_map_in(ctx, RNG_DOMAIN, iova, rig_virt_to_phys(rng_page),
                            IOMMU_DMA_RW));
    VV_TRY(iommu_dma_map(ctx, iova + PAGE_SIZE, rig_virt_to_phys(guard), IOMMU_DMA_RW));

    int completed = iommu_rng_fill(rng, iova);
    if (!iommu_dma_untouched(blk_page))
        TFAIL("RNG DMA reached the page of the block domain");
    if (!completed || iommu_dma_untouched(rng_page))
        TFAIL("RNG DMA did not reach the page of its domain");
    memset(rng_page, IOMMU_DMA_FILL, PAGE_SIZE);
    completed = iommu_blk_read(blk, 0, iova, 512);
    if (!iommu_dma_untouched(rng_page))
        TFAIL("block DMA reached the page of the RNG domain");
    if (!completed || iommu_dma_untouched(blk_page))
        TFAIL("block DMA did not reach the page of its domain");

    iommu_rng_fill(rng, iova + PAGE_SIZE);
    if (!iommu_dma_untouched(guard))
        TREJECT("RNG DMA used a mapping of the block domain");
    return TEST_PASS;
}

static test_result_t test_domain_isolation(struct virtio_dev *dev, struct vring *ring)
{
    struct iommu_dma ctx;
    struct iommu_rng rng = {0};
    test_result_t result = iommu_dma_open(&ctx, dev);
    if (result == TEST_PASS)
        result = iommu_rng_open(&rng);
    if (result == TEST_PASS) {
        struct iommu_blk blk = iommu_blk_setup(dev, ring);
        result = check(&ctx, &blk, &rng);
    }
    iommu_rng_close(&rng);
    return iommu_dma_close(&ctx, result);
}

REGISTER_TEST(I0205, VIRTIO_PCI_DEVICE_BLK, test_domain_isolation,
              "Devices in different domains stay isolated",
              VIRTIO_SPEC_V1_3, "5.13.6.5");
