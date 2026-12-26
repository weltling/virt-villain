/* SPDX-License-Identifier: Apache-2.0 */
/*
 * N0082: announce ack clears the announce bit
 *
 * Spec 5.1.6.6 says when VIRTIO_NET_S_ANNOUNCE is set in the
 * status config field the driver sends VIRTIO_NET_CTRL_ANNOUNCE
 * with command VIRTIO_NET_CTRL_ANNOUNCE_ACK and the device clears
 * the bit in response. Without an external trigger the bit is not
 * normally set, so this test issues the ACK unsolicited and
 * verifies the device handles a redundant ack without wedging
 * and without setting the bit afterwards.
 */
#include "virtio/virtio_test.h"

static test_result_t test_net_announce_ack_clears(struct virtio_dev *dev,
                                                  struct vring *vr)
{
    if (!dev->device_cfg ||
        dev->device_cfg_length < VIRTIO_NET_CFG_STATUS_OFFSET + 2)
        return TEST_SKIP;

    struct virtio_net_ctrl_hdr *hdr = rig_alloc_pages(1);
    uint8_t *ack = rig_alloc_pages(1);

    hdr->class = VIRTIO_NET_CTRL_ANNOUNCE;
    hdr->command = VIRTIO_NET_CTRL_ANNOUNCE_ACK;
    *ack = 0xFF;

    vv_desc(vr, 0, hdr, sizeof(*hdr), VRING_DESC_F_NEXT, 1);
    vv_desc(vr, 1, ack, 1, VRING_DESC_F_WRITE, 0);
    vring_raw_set_avail(vr, 0, 0);
    vring_raw_set_avail_idx(vr, 1);

    VV_TRY(vv_kick_and_wait(dev, vr, vr->queue, VV_TIMEOUT_MS));

    /* After ACK the status announce bit must be clear */
    volatile uint16_t *status = (volatile uint16_t *)(
        (uint8_t *)dev->device_cfg + VIRTIO_NET_CFG_STATUS_OFFSET);
    __sync_synchronize();
    if (*status & VIRTIO_NET_S_ANNOUNCE)
        TFAIL("*status & VIRTIO_NET_S_ANNOUNCE");

    return TEST_PASS;
}

REGISTER_TEST_Q_REQUIRES(N0082, VIRTIO_PCI_DEVICE_NET,
                         test_net_announce_ack_clears,
                         "ANNOUNCE_ACK leaves announce bit clear",
                         VIRTIO_SPEC_V1_2, "5.1.6.6", VV_QUEUE_LAST,
                         (1ULL << VIRTIO_NET_F_GUEST_ANNOUNCE) |
                         (1ULL << VIRTIO_NET_F_STATUS) |
                         (1ULL << VIRTIO_NET_F_CTRL_VQ), 3);
