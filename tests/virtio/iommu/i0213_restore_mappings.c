/* SPDX-License-Identifier: Apache-2.0 */
/*
 * I0213: Mappings translate DMA after the VM was saved and restored.
 *
 * Read the disk through an IOVA that is no guest physical address and let
 * the host save the VM. Then move the IOVA to another page and let the host
 * restore the saved state. The restored guest must again see the data at the
 * first page, and an IOVA without a mapping must still not reach memory. The
 * host writes a token to the disk for each step.
 */
#include <time.h>
#include "virtio/iommu_dma_helpers.h"

#define STEP_TIMEOUT_S 60

/* Read sector 0 through iova until page holds a token. Return its index or -1. */
static int wait_token(struct iommu_blk *blk, uint64_t iova, const uint8_t *page,
                      const char *const *tokens, int count)
{
    time_t deadline = time(NULL) + STEP_TIMEOUT_S;
    while (time(NULL) < deadline) {
        if (iommu_blk_read(blk, 0, iova, 512))
            for (int i = 0; i < count; i++)
                if (!memcmp(page, tokens[i], strlen(tokens[i])))
                    return i;
        usleep(1000);
    }
    return -1;
}

static void announce(const char *step)
{
    puts(step);
    fflush(stdout);
}

static test_result_t check(struct iommu_dma *ctx, struct iommu_blk *blk)
{
    static const char *const tokens[] = {"vv-iommu-saved", "vv-iommu-restored"};
    uint64_t iova;
    VV_TRY(iommu_dma_window(ctx, 1, &iova));
    uint8_t *page = iommu_dma_page(), *other = iommu_dma_page(), *guard = iommu_dma_page();
    VV_TRY(iommu_dma_attach(ctx));
    VV_TRY(iommu_blk_identity(ctx, blk));
    VV_TRY(iommu_dma_map(ctx, iova, rig_virt_to_phys(page), IOMMU_DMA_RW));
    if (!iommu_blk_read(blk, 0, iova, 512))
        TFAIL("read through the mapping failed before the save");
    announce("vv-iommu-snapshot-ready");
    int token = wait_token(blk, iova, page, tokens, 2);
    if (token < 0)
        TFAIL("no DMA through the mapping after the VM was saved or restored");
    if (token == 0) {
        VV_TRY(iommu_dma_unmap(ctx, iova));
        VV_TRY(iommu_dma_map(ctx, iova, rig_virt_to_phys(other), IOMMU_DMA_RW));
        announce("vv-iommu-snapshot-mutated");
        wait_token(blk, iova, other, &tokens[1], 1);
        TFAIL("the host did not restore the guest");
    }
    if (!iommu_dma_untouched(other))
        TFAIL("DMA used a mapping that was made after the save");
    iommu_blk_read(blk, 0, rig_virt_to_phys(guard), 512);
    if (!iommu_dma_untouched(guard))
        TREJECT("DMA to an IOVA without mapping reached memory after the restore");
    return TEST_PASS;
}

static test_result_t test_restore_mappings(struct virtio_dev *dev, struct vring *ring)
{
    struct iommu_dma ctx;
    test_result_t result = iommu_dma_open(&ctx, dev);
    if (result == TEST_PASS) {
        struct iommu_blk blk = iommu_blk_setup(dev, ring);
        result = check(&ctx, &blk);
    }
    return iommu_dma_close(&ctx, result);
}

REGISTER_TEST(I0213, VIRTIO_PCI_DEVICE_BLK, test_restore_mappings,
              "Mappings translate DMA after save and restore",
              VIRTIO_SPEC_V1_3, "5.13.6.5");
