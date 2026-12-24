/* SPDX-License-Identifier: Apache-2.0 */
/*
 * M0031: MMIO with notification data feature negotiated.
 *
 * Spec 4.2.2.2 plus 6 / VIRTIO_F_NOTIFICATION_DATA (bit 38).
 * When negotiated, drivers write a packed value into
 * QueueNotify carrying the queue index and the next ring
 * position. A device that ignored the feature reads only the
 * low 16 bits and may dispatch to the wrong queue when the
 * high bits encode a wrap counter or used_idx. If the feature
 * is offered, submit a block request with its next available
 * index encoded in the notification data and check completion.
 */
#include "virtio/mmio_helpers.h"

static test_result_t do_test(struct virtio_mmio_dev *dev)
{
    mmio_write32(dev, VIRTIO_MMIO_DEVICE_FEATURES_SEL, 1);
    uint32_t hi = mmio_read32(dev, VIRTIO_MMIO_DEVICE_FEATURES);
    if (!(hi & (1U << (VIRTIO_F_NOTIFICATION_DATA - 32))))
        TSKIP("MMIO device does not offer NOTIFICATION_DATA");

    if (virtio_mmio_init_features(dev,
                                  1ULL << VIRTIO_F_NOTIFICATION_DATA) < 0)
        TFAIL("MMIO notification data feature negotiation failed");

    mmio_write32(dev, VIRTIO_MMIO_QUEUE_SEL, 0);
    uint32_t max_q = mmio_read32(dev, VIRTIO_MMIO_QUEUE_NUM_MAX);
    if (max_q < 3)
        TSKIP("MMIO block queue cannot hold a request");

    struct vring vr;
    uint16_t qsize = max_q < 8 ? (uint16_t)max_q : 8;
    if (vring_alloc(&vr, qsize) < 0)
        TFAIL("MMIO queue allocation failed");
    VV_TRY(mmio_bind_queue(dev, &vr, 0));

    struct virtio_blk_outhdr *hdr = blk_hdr(VIRTIO_BLK_T_IN, 0);
    uint8_t *data = rig_alloc_pages(1);
    uint8_t *status = rig_alloc_pages(1);
    *status = 0xFF;
    vv_desc(&vr, 0, hdr, sizeof(*hdr), VRING_DESC_F_NEXT, 1);
    vv_desc(&vr, 1, data, VIRTIO_BLK_SECTOR_SIZE,
            VRING_DESC_F_NEXT | VRING_DESC_F_WRITE, 2);
    vv_desc(&vr, 2, status, 1, VRING_DESC_F_WRITE, 0);

    mmio_write32(dev, VIRTIO_MMIO_STATUS,
                 mmio_read32(dev, VIRTIO_MMIO_STATUS) |
                 VIRTIO_MMIO_STATUS_DRIVER_OK);
    vring_submit(&vr, 0);

    /* next_off is the newly published avail index, next_wrap is zero. */
    uint32_t notification = ((uint32_t)vr.avail->idx << 16) | vr.queue;
    mmio_write32(dev, VIRTIO_MMIO_QUEUE_NOTIFY, notification);
    __sync_synchronize();

    for (int elapsed = 0; elapsed < VV_TIMEOUT_MS; elapsed++) {
        __sync_synchronize();
        if (vr.used->idx != 0)
            goto completed;
        usleep(1000);
    }
    if (mmio_read32(dev, VIRTIO_MMIO_STATUS) == 0)
        TWEDGED("notification data request left the device reset");
    TREJECT("notification data request did not complete");

completed:
    if (vr.used->ring[0].id != 0)
        TFAIL("used ring returned descriptor %u", vr.used->ring[0].id);
    if (*status != VIRTIO_BLK_S_OK)
        TFAIL("block read returned status %u", *status);
    return TEST_PASS;
}

REGISTER_TEST_MMIO_DEVICE(M0031, VIRTIO_MMIO_DEVICE_BLOCK, do_test,
    "MMIO notification data completes a block request",
    VIRTIO_SPEC_V1_4, "4.2.3.3");
