/* SPDX-License-Identifier: Apache-2.0 */
/*
 * I0204: DMA that starts inside a mapping stops at its end.
 *
 * Read two sectors into a buffer whose first half lies at the end of a
 * writable mapping. The page behind it follows in guest physical memory as
 * well, so a device that translates only the start of the buffer writes
 * there. Spec 5.13.6.5.2: the device MUST NOT allow writes to a range mapped
 * without the WRITE flag, so a change of that page is FAIL when its IOVA is
 * mapped read only. Without any mapping it is REJECT, since the spec gives
 * no MUST for it.
 */
#include "virtio/iommu_dma_helpers.h"

#define PAGES 256

/* Find two pages that follow each other in guest physical memory. */
static int neighbors(uint8_t **low, uint8_t **high)
{
    static uint8_t *pages[PAGES];
    for (unsigned i = 0; i < PAGES; i++) {
        pages[i] = iommu_dma_page();
        for (unsigned j = 0; j < i; j++) {
            uint64_t a = rig_virt_to_phys(pages[i]), b = rig_virt_to_phys(pages[j]);
            if (a + PAGE_SIZE != b && b + PAGE_SIZE != a)
                continue;
            *low = a < b ? pages[i] : pages[j];
            *high = a < b ? pages[j] : pages[i];
            return 1;
        }
    }
    return 0;
}

static test_result_t check(struct iommu_dma *ctx, struct iommu_blk *blk)
{
    uint8_t *data, *guard;
    uint64_t iova;
    if (!neighbors(&data, &guard))
        TSKIP("no adjacent guest physical pages among %u", PAGES);
    VV_TRY(iommu_dma_window(ctx, 2, &iova));
    VV_TRY(iommu_dma_attach(ctx));
    VV_TRY(iommu_blk_identity(ctx, blk));
    VV_TRY(iommu_dma_map(ctx, iova, rig_virt_to_phys(data), IOMMU_DMA_RW));
    VV_TRY(iommu_dma_map(ctx, iova + PAGE_SIZE, rig_virt_to_phys(guard),
                         VIRTIO_IOMMU_MAP_F_READ));
    if (!iommu_blk_read(blk, 0, iova + PAGE_SIZE - 512, 512))
        TFAIL("read into the end of a writable mapping failed");

    iommu_blk_read(blk, 0, iova + PAGE_SIZE - 512, 1024);
    if (!iommu_dma_untouched(guard))
        TFAIL("DMA ran from a writable into a read only mapping");
    VV_TRY(iommu_dma_unmap(ctx, iova + PAGE_SIZE));
    iommu_blk_read(blk, 0, iova + PAGE_SIZE - 512, 1024);
    if (!iommu_dma_untouched(guard))
        TREJECT("DMA ran from a mapping into an unmapped page");
    return TEST_PASS;
}

static test_result_t test_dma_crosses_mapping_end(struct virtio_dev *dev, struct vring *ring)
{
    struct iommu_dma ctx;
    test_result_t result = iommu_dma_open(&ctx, dev);
    if (result == TEST_PASS) {
        struct iommu_blk blk = iommu_blk_setup(dev, ring);
        result = check(&ctx, &blk);
    }
    return iommu_dma_close(&ctx, result);
}

REGISTER_TEST(I0204, VIRTIO_PCI_DEVICE_BLK, test_dma_crosses_mapping_end,
              "DMA stops at the end of a virtio-iommu mapping",
              VIRTIO_SPEC_V1_3, "5.13.6.5.2");
