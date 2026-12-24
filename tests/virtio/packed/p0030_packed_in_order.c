/* SPDX-License-Identifier: Apache-2.0 */
/*
 * P0030: Packed virtqueue with sequential IN_ORDER submission (spec 2.8.8)
 *
 * Submit multiple block requests sequentially in packed mode and verify
 * their completion batches remain ordered.
 */
#include "virtio/virtio_test.h"

static test_result_t test_in_order_packed(struct virtio_dev *dev,
                                          struct vring_packed *vr)
{
    if (vr->size < 9)
        return TEST_SKIP;

    struct virtio_blk_outhdr *headers[3];
    uint8_t *data[3];
    uint8_t *statuses[3];
    for (uint16_t request = 0; request < 3; request++) {
        headers[request] = blk_hdr(VIRTIO_BLK_T_IN, request);
        data[request] = rig_alloc_pages(1);
        statuses[request] = rig_alloc_pages(1);
        *statuses[request] = 0xFF;

        struct vring_packed_desc descriptors[3] = {
            {
                .addr = rig_virt_to_phys(headers[request]),
                .len = sizeof(*headers[request]),
                .flags = VRING_PACKED_DESC_F_NEXT,
            },
            {
                .addr = rig_virt_to_phys(data[request]),
                .len = VIRTIO_BLK_SECTOR_SIZE,
                .flags = VRING_PACKED_DESC_F_NEXT |
                         VRING_PACKED_DESC_F_WRITE,
            },
            {
                .addr = rig_virt_to_phys(statuses[request]),
                .len = 1,
                .flags = VRING_PACKED_DESC_F_WRITE,
            },
        };
        uint16_t head;
        uint8_t wrap;
        if (vring_packed_submit_chain(vr, descriptors, 3, request,
                                      &head, &wrap) < 0)
            TFAIL("request %u packed submission failed", request);
    }

    __sync_synchronize();
    virtio_pci_kick(dev, vr->queue);

    int elapsed = 0;
    uint16_t completed = 0;
    while (completed < 3 && elapsed < VV_TIMEOUT_MS * 1000) {
        usleep(10000);
        uint16_t id;
        if (vring_packed_next_used(vr, &id, NULL) == 0) {
            if (id < completed || id >= 3)
                TFAIL("packed completion ID %u is out of order", id);
            uint16_t next_completed = id + 1;
            for (uint16_t request = completed; request < next_completed;
                 request++) {
                if (*statuses[request] != VIRTIO_BLK_S_OK)
                    TFAIL("request %u returned status %u", request,
                          *statuses[request]);
            }
            vring_packed_advance_used(vr, 3 * (next_completed - completed));
            completed = next_completed;
        }
        elapsed += 10000;
    }

    if (completed == 3)
        return TEST_PASS;

    uint8_t status = dev->common->device_status;
    if (status == 0)
        TWEDGED("status == 0");
    TREJECT("not all packed requests completed");
}

REGISTER_TEST_PACKED_REQUIRES(P0030, VIRTIO_PCI_DEVICE_BLK,
                     test_in_order_packed,
                     "Packed sequential submission verifying in-order used",
                     VIRTIO_SPEC_V1_2, "2.8.8",
                     1ULL << VIRTIO_F_IN_ORDER);
