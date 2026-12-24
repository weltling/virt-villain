/* SPDX-License-Identifier: Apache-2.0 */
/*
 * I0206: Two devices in one domain share its mappings.
 *
 * Attach an RNG device to the domain of a block device after the domain has
 * mappings. Spec 5.13.6.3.2: the device MAY attach a second endpoint or
 * reject it with UNSUPP, which skips the test. Both devices must reach the
 * page behind one IOVA. After the RNG device is detached it MUST NOT access
 * any mapping of the domain, spec 5.13.6.4.2, while the block device keeps
 * its access.
 */
#include "virtio/iommu_dma_helpers.h"

static test_result_t check(struct iommu_dma *ctx, struct iommu_blk *blk,
                           struct iommu_rng *rng)
{
    uint64_t iova;
    VV_TRY(iommu_dma_window(ctx, 1, &iova));
    uint8_t *page = iommu_dma_page();
    VV_TRY(iommu_dma_attach(ctx));
    VV_TRY(iommu_blk_identity(ctx, blk));
    VV_TRY(iommu_rng_identity(ctx, rng, IOMMU_DMA_DOMAIN));
    VV_TRY(iommu_dma_map(ctx, iova, rig_virt_to_phys(page), IOMMU_DMA_RW));
    VV_TRY(iommu_dma_attach_to(ctx, rng->endpoint, IOMMU_DMA_DOMAIN));

    if (!iommu_rng_fill(rng, iova) || iommu_dma_untouched(page))
        TFAIL("RNG DMA did not reach the shared mapping");
    memset(page, IOMMU_DMA_FILL, PAGE_SIZE);
    if (!iommu_blk_read(blk, 0, iova, 512) || iommu_dma_untouched(page))
        TFAIL("block DMA did not reach the shared mapping");

    VV_TRY(iommu_dma_detach(ctx, rng->endpoint, IOMMU_DMA_DOMAIN));
    memset(page, IOMMU_DMA_FILL, PAGE_SIZE);
    iommu_rng_fill(rng, iova);
    if (!iommu_dma_untouched(page))
        TFAIL("the detached RNG device still used a mapping of the domain");
    if (!iommu_blk_read(blk, 0, iova, 512) || iommu_dma_untouched(page))
        TFAIL("block DMA failed after another device left the domain");
    return TEST_PASS;
}

static test_result_t test_shared_domain(struct virtio_dev *dev, struct vring *ring)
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

REGISTER_TEST(I0206, VIRTIO_PCI_DEVICE_BLK, test_shared_domain,
              "Devices in one domain share its mappings",
              VIRTIO_SPEC_V1_3, "5.13.6.4.2");
