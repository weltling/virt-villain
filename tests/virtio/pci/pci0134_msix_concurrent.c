/* SPDX-License-Identifier: Apache-2.0 */
/*
 * PCI0134: Concurrent writes to the MSI-X Table lose no update.
 *
 * PCIe Base 6.4 sections 7.7.2.5 to 7.7.2.8 make every field of an entry a
 * read write register of its own. Four threads write addresses, data, Mask
 * bits and the Function Mask while block reads interrupt. Each field must
 * hold the last value of its only writer at the end. Every read must
 * complete, and a read must deliver an interrupt once the table is restored.
 */
#include "virtio/msix_helpers.h"

static test_result_t check(struct msix_test *ctx)
{
    return msix_check(ctx, rig_msix_check_concurrent);
}

static test_result_t test(struct virtio_dev *dev)
{
    return msix_run(dev, 1, check);
}

REGISTER_TEST_DEV_REQUIRES(PCI0134, VIRTIO_PCI_DEVICE_BLK, test,
                           "concurrent MSI-X Table writes lose no update",
                           VIRTIO_SPEC_V1_2, "4.1.5.1.2",
                           1ULL << VIRTIO_F_VERSION_1, 1);
