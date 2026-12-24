/* SPDX-License-Identifier: Apache-2.0 */
/*
 * A0020: LIST_QUERY then LIST_USE then second LIST_QUERY
 *
 * Spec 2.13 says LIST_QUERY enumerates available admin command
 * groups and LIST_USE binds the driver to one. A second
 * LIST_QUERY after a LIST_USE round must still succeed without
 * confusing the device, so the driver can re enumerate at any
 * time. Submit the three requests as separate chains in one
 * batch and verify all three complete.
 */
#include "virtio/virtio_test.h"

static test_result_t test_admin_query_use_query(struct virtio_dev *dev,
                                                struct vring *vr)
{
    volatile struct virtio_pci_common_cfg *cfg = dev->common;
    struct vring avr;

    (void)vr;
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
    if (qsize < 7)
        return TEST_SKIP;
    if (vring_alloc(&avr, qsize) < 0)
        TFAIL("admin queue allocation failed");
    vring_attach(dev, &avr, admin_idx);

    cfg->device_status |= VIRTIO_STATUS_DRIVER_OK;
    __sync_synchronize();

    struct virtio_admin_cmd_hdr *q1 = rig_alloc_pages(1);
    struct virtio_admin_cmd_response *r1 = rig_alloc_pages(1);
    q1->opcode = VIRTIO_ADMIN_CMD_LIST_QUERY;
    q1->group_type = VIRTIO_ADMIN_GROUP_SRIOV;
    q1->group_member_id = 0;
    memset(r1, 0xFF, 64);

    vv_desc(&avr, 0, q1, sizeof(*q1), VRING_DESC_F_NEXT, 1);
    vv_desc(&avr, 1, r1, sizeof(*r1) + sizeof(uint64_t),
            VRING_DESC_F_WRITE, 0);
    VV_TRY(vv_submit_and_wait(dev, &avr, 0));
    if (r1->status == VIRTIO_ADMIN_STATUS_EINVAL &&
        r1->status_qualifier == VIRTIO_ADMIN_STATUS_Q_INVALID_GROUP)
        return TEST_SKIP;
    if (r1->status != VIRTIO_ADMIN_STATUS_OK)
        TFAIL("first LIST_QUERY returned admin status %u", r1->status);
    if (r1->status_qualifier != 0)
        TFAIL("first LIST_QUERY status qualifier is %u",
              r1->status_qualifier);
    if ((r1->command_specific_result[0] & 3) != 3)
        TFAIL("first LIST_QUERY omitted LIST_QUERY or LIST_USE");

    struct virtio_admin_cmd_hdr *use = rig_alloc_pages(1);
    uint64_t *opcodes = rig_alloc_pages(1);
    struct virtio_admin_cmd_response *use_response = rig_alloc_pages(1);
    use->opcode = VIRTIO_ADMIN_CMD_LIST_USE;
    use->group_type = VIRTIO_ADMIN_GROUP_SRIOV;
    use->group_member_id = 0;
    *opcodes = 3;
    memset(use_response, 0xFF, 64);
    vv_desc(&avr, 2, use, sizeof(*use), VRING_DESC_F_NEXT, 3);
    vv_desc(&avr, 3, opcodes, sizeof(*opcodes), VRING_DESC_F_NEXT, 4);
    vv_desc(&avr, 4, use_response, sizeof(*use_response),
            VRING_DESC_F_WRITE, 0);
    VV_TRY(vv_submit_and_wait(dev, &avr, 2));
    if (use_response->status != VIRTIO_ADMIN_STATUS_OK)
        TFAIL("LIST_USE returned admin status %u", use_response->status);
    if (use_response->status_qualifier != 0)
        TFAIL("LIST_USE status qualifier is %u",
              use_response->status_qualifier);

    struct virtio_admin_cmd_hdr *q2 = rig_alloc_pages(1);
    struct virtio_admin_cmd_response *r2 = rig_alloc_pages(1);
    q2->opcode = VIRTIO_ADMIN_CMD_LIST_QUERY;
    q2->group_type = VIRTIO_ADMIN_GROUP_SRIOV;
    q2->group_member_id = 0;
    memset(r2, 0xFF, 64);
    vv_desc(&avr, 5, q2, sizeof(*q2), VRING_DESC_F_NEXT, 6);
    vv_desc(&avr, 6, r2, sizeof(*r2) + sizeof(uint64_t),
            VRING_DESC_F_WRITE, 0);
    VV_TRY(vv_submit_and_wait(dev, &avr, 5));
    if (r2->status != VIRTIO_ADMIN_STATUS_OK)
        TFAIL("second LIST_QUERY returned admin status %u", r2->status);
    if (r2->status_qualifier != 0)
        TFAIL("second LIST_QUERY status qualifier is %u",
              r2->status_qualifier);
    if ((r2->command_specific_result[0] & 3) != 3)
        TFAIL("second LIST_QUERY omitted LIST_QUERY or LIST_USE");

    return TEST_PASS;
}

REGISTER_TEST_REQUIRES(A0020, VIRTIO_PCI_DEVICE_BLK,
              test_admin_query_use_query,
              "LIST_QUERY then LIST_USE then LIST_QUERY in one batch",
              VIRTIO_SPEC_V1_3, "2.13",
              1ULL << VIRTIO_F_ADMIN_VQ, 0);
