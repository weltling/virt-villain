/* SPDX-License-Identifier: Apache-2.0 */
/*
 * T0085: Split virtqueue with VIRTIO_F_IN_ORDER (spec 2.7.9)
 *
 * Submit multiple requests and verify their completion batches remain
 * ordered with VIRTIO_F_IN_ORDER negotiated.
 */
#include "virtio/virtio_test.h"

static test_result_t test_in_order_split(struct virtio_dev *dev,
                                         struct vring *vr)
{
    /* Submit 4 sequential read requests */
    struct virtio_blk_outhdr *hdrs[4];
    uint8_t *datas[4];
    uint8_t *sts[4];

    for (int i = 0; i < 4; i++) {
        hdrs[i] = rig_alloc_pages(1);
        datas[i] = rig_alloc_pages(1);
        sts[i] = rig_alloc_pages(1);

        hdrs[i]->type = VIRTIO_BLK_T_IN;
        hdrs[i]->ioprio = 0;
        hdrs[i]->sector = (uint64_t)i;
        *sts[i] = 0xFF;
    }

    /* Set up 4 chains: desc 0-2, 3-5, 6-8, 9-11 */
    for (int i = 0; i < 4; i++) {
        int base = i * 3;
        vv_desc(vr, base, hdrs[i], sizeof(*hdrs[i]), VRING_DESC_F_NEXT,
                base + 1);
        vv_desc(vr, base + 1, datas[i], 512,
                VRING_DESC_F_NEXT | VRING_DESC_F_WRITE, base + 2);
        vv_desc(vr, base + 2, sts[i], 1, VRING_DESC_F_WRITE, 0);
        vring_raw_set_avail(vr, i, base);
    }
    vring_raw_set_avail_idx(vr, 4);

    /* Single kick for all 4 */
    uint16_t before = vr->used->idx;
    __sync_synchronize();
    virtio_pci_kick(dev, vr->queue);

    int elapsed = 0;
    uint16_t completed = 0;
    uint16_t used_slot = before;
    while (completed < 4 && elapsed < VV_TIMEOUT_MS * 1000) {
        __sync_synchronize();
        uint16_t used_idx = vr->used->idx;
        while (used_slot != used_idx) {
            uint32_t used_id = vr->used->ring[used_slot % vr->size].id;
            if (used_id % 3 != 0 || used_id >= 12)
                TFAIL("used ring returned unexpected descriptor %u", used_id);
            uint16_t request = (uint16_t)(used_id / 3);
            if (request < completed)
                TFAIL("request %u completed after request %u",
                      request, completed - 1);
            completed = request + 1;
            used_slot++;
        }
        if (completed == 4)
            break;
        usleep(10000);
        elapsed += 10000;
    }

    if (completed < 4) {
        uint8_t status = dev->common->device_status;
        if (status == 0)
            TWEDGED("status == 0");
        TREJECT("last request did not complete");
    }

    for (int i = 0; i < 4; i++)
        if (*sts[i] != VIRTIO_BLK_S_OK)
            TFAIL("request %d returned status %u", i, *sts[i]);

    return TEST_PASS;
}

REGISTER_TEST_REQUIRES(T0085, VIRTIO_PCI_DEVICE_BLK, test_in_order_split,
              "Sequential requests verify in-order used ring completion",
              VIRTIO_SPEC_V1_2, "2.7.9",
              1ULL << VIRTIO_F_IN_ORDER, 0);
