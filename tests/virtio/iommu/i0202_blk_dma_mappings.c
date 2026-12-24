/* SPDX-License-Identifier: Apache-2.0 */
/*
 * I0202: Block DMA follows the virtio-iommu mappings of its domain.
 *
 * Attach the block device to a domain, identity map its rings and
 * request pages and read sector 0 through IOVAs. Spec 5.13.6.5.2: the
 * device MUST NOT allow writes to a range mapped without the WRITE
 * flag, so a read into a read only mapping that changes the page is
 * FAIL. A read through a writable mapping must return the data that
 * the same read returned before the attach. DMA to an IOVA without a
 * mapping, before or after UNMAP, must not reach the page that a
 * bypassing device would hit. That is REJECT, since the spec gives no
 * MUST for it.
 */
#include "virtio/iommu_dma_helpers.h"

static test_result_t check(struct iommu_dma *ctx, struct iommu_blk *blk)
{
    uint8_t *reference = rig_alloc_pages(1);
    if (!iommu_blk_read(blk, 0, rig_virt_to_phys(reference), 512))
        TSKIP("block read before the attach did not complete");

    uint64_t writable;
    VV_TRY(iommu_dma_window(ctx, 2, &writable));
    uint64_t readable = writable + PAGE_SIZE;
    uint8_t *data = iommu_dma_page();
    uint8_t *protected = iommu_dma_page();
    uint8_t *guard = iommu_dma_page();

    VV_TRY(iommu_dma_attach(ctx));
    VV_TRY(iommu_blk_identity(ctx, blk));
    VV_TRY(iommu_dma_map(ctx, writable, rig_virt_to_phys(data), IOMMU_DMA_RW));
    VV_TRY(iommu_dma_map(ctx, readable, rig_virt_to_phys(protected),
                         VIRTIO_IOMMU_MAP_F_READ));

    if (!iommu_blk_read(blk, 0, writable, 512))
        TFAIL("read through a writable mapping did not complete with OK");
    if (memcmp(data, reference, 512))
        TFAIL("read through a writable mapping returned different data");

    iommu_blk_read(blk, 0, readable, 512);
    if (!iommu_dma_untouched(protected))
        TFAIL("device wrote through a mapping without the WRITE flag");

    test_result_t verdict = TEST_PASS;
    iommu_blk_read(blk, 0, rig_virt_to_phys(guard), 512);
    if (!iommu_dma_untouched(guard)) {
        printf("vv-reject DMA to an IOVA without mapping reached memory\n");
        verdict = TEST_REJECT;
    }
    VV_TRY(iommu_dma_unmap(ctx, writable));
    memset(data, IOMMU_DMA_FILL, PAGE_SIZE);
    iommu_blk_read(blk, 0, writable, 512);
    if (!iommu_dma_untouched(data)) {
        printf("vv-reject DMA through an unmapped IOVA reached memory\n");
        verdict = TEST_REJECT;
    }
    return verdict;
}

static test_result_t test_blk_dma_mappings(struct virtio_dev *dev,
                                           struct vring *ring)
{
    struct iommu_dma ctx;
    test_result_t result = iommu_dma_open(&ctx, dev);
    if (result == TEST_PASS) {
        struct iommu_blk blk = iommu_blk_setup(dev, ring);
        result = check(&ctx, &blk);
    }
    return iommu_dma_close(&ctx, result);
}

REGISTER_TEST(I0202, VIRTIO_PCI_DEVICE_BLK, test_blk_dma_mappings,
              "Block DMA follows the virtio-iommu domain mappings",
              VIRTIO_SPEC_V1_3, "5.13.6.5.2");
