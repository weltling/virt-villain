/* SPDX-License-Identifier: Apache-2.0 */
/*
 * PCI0133: A live MSI-X entry can change its message without harm.
 *
 * PCIe Base 6.4 section 6.1.4.5 leaves the result undefined when software
 * changes the message of an unmasked entry. The VMM must contain it. One
 * thread keeps writing valid and invalid messages into entry 0 while block
 * reads interrupt on it. Every read must complete. After the driver masks
 * the entry and programs it properly, a read must deliver an interrupt.
 */
#include "virtio/msix_helpers.h"

static test_result_t check(struct msix_test *ctx)
{
    return msix_check(ctx, rig_msix_check_reprogram);
}

static test_result_t test(struct virtio_dev *dev)
{
    return msix_run(dev, 1, check);
}

REGISTER_TEST_DEV_REQUIRES(PCI0133, VIRTIO_PCI_DEVICE_BLK, test,
                           "live MSI-X entry changes its message without harm",
                           VIRTIO_SPEC_V1_2, "4.1.5.1.2",
                           1ULL << VIRTIO_F_VERSION_1, 1);
