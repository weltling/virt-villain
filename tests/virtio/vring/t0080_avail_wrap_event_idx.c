/* SPDX-License-Identifier: Apache-2.0 */
/*
 * T0080: Event index near UINT16_MAX with a valid available ring index.
 *
 * The event threshold is near wrap while the request uses the queue's
 * ordinary initial index. The driver must negotiate EVENT_IDX before
 * using the event field.
 */
#include "virtio/virtio_test.h"

static test_result_t test_avail_wrap_event_idx(struct virtio_dev *dev,
                                               struct vring *vr)
{
    struct virtio_blk_outhdr *hdr = blk_hdr(VIRTIO_BLK_T_IN, 0);
    uint8_t *data = rig_alloc_pages(1);
    uint8_t *status = rig_alloc_pages(1);
    uint16_t event_val = UINT16_MAX - 1;

    *status = 0xFF;
    memcpy((void *)&vr->avail->ring[vr->size], &event_val,
           sizeof(event_val));
    __sync_synchronize();

    vv_desc(vr, 0, hdr, sizeof(*hdr), VRING_DESC_F_NEXT, 1);
    vv_desc(vr, 1, data, 512, VRING_DESC_F_NEXT | VRING_DESC_F_WRITE, 2);
    vv_desc(vr, 2, status, 1, VRING_DESC_F_WRITE, 0);

    vring_raw_set_avail(vr, 0, 0);
    vring_raw_set_avail_idx(vr, 1);

    return vv_kick_and_wait(dev, vr, 0, VV_TIMEOUT_MS);
}

REGISTER_TEST_REQUIRES(T0080, VIRTIO_PCI_DEVICE_BLK,
                       test_avail_wrap_event_idx,
                       "Event threshold near UINT16_MAX with EVENT_IDX",
                       VIRTIO_SPEC_V1_2, "2.7.7",
                       1ULL << VIRTIO_F_EVENT_IDX, 0);
