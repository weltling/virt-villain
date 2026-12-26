/* SPDX-License-Identifier: Apache-2.0 */
/*
 * B0119: blk_discard_max_segments
 *
 * Submit a discard request with multiple segments in a single descriptor.
 * Spec 5.2.6.2: max_discard_seg limits how many segments can appear.
 * Submit more than one segment to exercise batched discard parsing.
 */
#include "virtio/virtio_test.h"

/* max_discard_seg offset in virtio_blk_config: byte 44 (uint32) */
#define CFG_MAX_DISCARD_SEG_OFF 44

static test_result_t test_blk_discard_max_segments(struct virtio_dev *dev,
                                                   struct vring *vr)
{
    if (!dev->device_cfg ||
        dev->device_cfg_length < CFG_MAX_DISCARD_SEG_OFF + sizeof(uint32_t))
        return TEST_SKIP;

    volatile uint32_t *max_seg =
        (volatile uint32_t *)((uint8_t *)dev->device_cfg +
                              CFG_MAX_DISCARD_SEG_OFF);
    if (*max_seg < 2)
        TSKIP("device supports fewer than two discard segments");

    struct virtio_blk_outhdr *hdr = blk_hdr(VIRTIO_BLK_T_DISCARD, 0);
    /* Pack multiple discard segments into one buffer */
    struct virtio_blk_discard_write_zeroes *segs = rig_alloc_pages(1);
    uint8_t *status = rig_alloc_pages(1);

    /* Two non-contiguous discard segments */
    segs[0].sector = 0;
    segs[0].num_sectors = 8;
    segs[0].flags = 0;
    segs[1].sector = 64;
    segs[1].num_sectors = 8;
    segs[1].flags = 0;

    *status = 0xFF;

    vv_desc(vr, 0, hdr, sizeof(*hdr), VRING_DESC_F_NEXT, 1);
    vv_desc(vr, 1, segs, sizeof(*segs) * 2, VRING_DESC_F_NEXT, 2);
    vv_desc(vr, 2, status, 1, VRING_DESC_F_WRITE, 0);

    VV_TRY(vv_submit_and_wait(dev, vr, 0));
    if (*status != VIRTIO_BLK_S_OK)
        TFAIL("DISCARD returned status %u, expected OK", *status);
    return TEST_PASS;
}

REGISTER_TEST_REQUIRES(B0119, VIRTIO_PCI_DEVICE_BLK,
                       test_blk_discard_max_segments,
                       "Discard with multiple segments",
                       VIRTIO_SPEC_V1_2, "5.2.6.2",
                       1ULL << VIRTIO_BLK_F_DISCARD, 0);
