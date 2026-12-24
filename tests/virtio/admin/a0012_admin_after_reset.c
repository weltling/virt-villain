/* SPDX-License-Identifier: Apache-2.0 */
/*
 * A0012: admin_cmd_after_device_reset
 *
 * Reset the device, reinitialize, then submit an admin command.
 * Tests whether the admin virtqueue is usable after a reset cycle.
 */
#include "virtio/virtio_test.h"

static test_result_t test_admin_after_reset(struct virtio_dev *dev)
{
    volatile struct virtio_pci_common_cfg *cfg = dev->common;

    if (dev->common_length <
        offsetof(struct virtio_pci_common_cfg, admin_queue_num) +
        sizeof(cfg->admin_queue_num))
        TFAIL("common config does not expose admin queue fields");
    if (virtio_pci_init_features(dev, 1ULL << VIRTIO_F_ADMIN_VQ) < 0)
        TFAIL("device reset or ADMIN_VQ negotiation failed");

    uint16_t admin_num = cfg->admin_queue_num;
    uint16_t admin_idx = cfg->admin_queue_index;
    if (admin_num == 0)
        TFAIL("admin_queue_num is 0 despite ADMIN_VQ being negotiated");
    if (admin_idx >= cfg->num_queues ||
        admin_num > cfg->num_queues - admin_idx)
        TFAIL("admin queue range %u+%u exceeds %u queues",
              admin_idx, admin_num, cfg->num_queues);

    uint16_t qsize = virtio_pci_queue_size_clamp(dev, admin_idx, 16);
    if (qsize < 2)
        return TEST_SKIP;

    struct vring avr;
    if (vring_alloc(&avr, qsize) < 0)
        TFAIL("admin queue allocation failed");
    vring_attach(dev, &avr, admin_idx);

    cfg->device_status |= VIRTIO_STATUS_DRIVER_OK;
    __sync_synchronize();

    struct virtio_admin_cmd_hdr *cmd = rig_alloc_pages(1);
    struct virtio_admin_cmd_response *response = rig_alloc_pages(1);
    cmd->opcode = VIRTIO_ADMIN_CMD_LIST_QUERY;
    cmd->group_type = VIRTIO_ADMIN_GROUP_SRIOV;
    cmd->group_member_id = 0;
    memset(response, 0xFF, 64);

    vv_desc(&avr, 0, cmd, sizeof(*cmd), VRING_DESC_F_NEXT, 1);
    vv_desc(&avr, 1, response, 64, VRING_DESC_F_WRITE, 0);

    VV_TRY(vv_submit_and_wait(dev, &avr, 0));
    if (response->status == VIRTIO_ADMIN_STATUS_EINVAL &&
        response->status_qualifier == VIRTIO_ADMIN_STATUS_Q_INVALID_GROUP)
        return TEST_SKIP;
    if (response->status != VIRTIO_ADMIN_STATUS_OK)
        TFAIL("LIST_QUERY returned admin status %u", response->status);
    if (response->status_qualifier != 0)
        TFAIL("LIST_QUERY status qualifier is %u",
              response->status_qualifier);
    return TEST_PASS;
}

REGISTER_TEST_DEV_REQUIRES(A0012, VIRTIO_PCI_DEVICE_BLK,
                  test_admin_after_reset,
                  "Admin command submitted after device reset cycle",
                  VIRTIO_SPEC_V1_3, "2.13",
                  1ULL << VIRTIO_F_ADMIN_VQ, 0);
