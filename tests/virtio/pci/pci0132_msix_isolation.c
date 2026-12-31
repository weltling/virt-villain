/* SPDX-License-Identifier: Apache-2.0 */
/*
 * PCI0132: MSI-X structures share no 4 KiB block with virtio structures.
 *
 * PCIe Base 6.4 section 7.7.2 lets a BAR hold the MSI-X Table or PBA beside
 * other registers only if they have no naturally aligned 4 KiB block in
 * common. Spec 4.1.4 gives the BAR, offset and length of every virtio
 * structure in a vendor capability. The offset and length of a shared
 * memory region have 64 bits. The PCI configuration access capability has
 * no region of its own.
 */
#include <inttypes.h>
#include "rig/msix.h"
#include "virtio/virtio_test.h"

static test_result_t check(int fd)
{
    char error[256];
    struct rig_msix_layout layout;
    struct pci_cap_iterator iterator = {0};
    uint8_t id;
    int position, found = rig_msix_layout(fd, &layout, error, sizeof(error));
    unsigned failures = 0, structures = 0;
    if (found < 0)
        TFAIL("%s", error);
    if (!found)
        TSKIP("MSI-X capability unavailable");
    while ((position = pci_cap_next(fd, &iterator, &id, error, sizeof(error))) > 0) {
        uint8_t type = pci_cfg_read8(fd, position + 3), bar = pci_cfg_read8(fd, position + 4);
        if (id != PCI_CAP_ID_VNDR || !type || type == VIRTIO_PCI_CAP_PCI_CFG ||
            type > VIRTIO_PCI_CAP_SHARED_MEM)
            continue;
        uint64_t offset = pci_cfg_read32(fd, position + 8);
        uint64_t length = pci_cfg_read32(fd, position + 12);
        if (type == VIRTIO_PCI_CAP_SHARED_MEM) {
            offset |= (uint64_t)pci_cfg_read32(fd, position + 16) << 32;
            length |= (uint64_t)pci_cfg_read32(fd, position + 20) << 32;
        }
        ++structures;
        if (!rig_msix_shares_page(&layout, bar, offset, length))
            continue;
        printf("vv-fail virtio structure %u in BAR %u at 0x%" PRIx64 " with 0x%" PRIx64
               " bytes shares a 4 KiB block with the MSI-X Table in BAR %u at 0x%" PRIx64
               " or the PBA in BAR %u at 0x%" PRIx64 "\n", type, bar, offset, length,
               layout.table_bar, layout.table_offset, layout.pba_bar, layout.pba_offset);
        ++failures;
    }
    if (position < 0)
        TFAIL("%s", error);
    if (!structures)
        TFAIL("no virtio structure found");
    return failures ? TEST_FAIL : TEST_PASS;
}

static test_result_t test(struct virtio_dev *dev)
{
    int fd = pci_cfg_open(dev->slot);
    if (fd < 0)
        TFAIL("open PCI configuration: %s", strerror(errno));
    test_result_t result = check(fd);
    close(fd);
    return result;
}

REGISTER_TEST_DEV(PCI0132, VIRTIO_PCI_DEVICE_BLK, test,
                  "MSI-X structures share no 4 KiB block with virtio structures",
                  VIRTIO_SPEC_V1_2, "4.1.4");
