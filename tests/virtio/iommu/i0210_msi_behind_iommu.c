/* SPDX-License-Identifier: Apache-2.0 */
/*
 * I0210: MSI-X of a device behind virtio-iommu arrives.
 *
 * Attach a block device with a live MSI-X vector to a domain and complete a
 * read. Spec 5.13.6.8.1: an MSI RESV_MEM property describes the doorbell,
 * which the driver cannot map. Without that property the driver maps the
 * doorbell itself. In both cases the interrupt must arrive. The doorbell is
 * the message address that Linux programmed.
 */
#include "virtio/iommu_dma_helpers.h"
#include "virtio/msix_helpers.h"

#define PROBE_READABLE 72
#define RESV_MEM_T_MSI 1

struct resv_mem {
    struct virtio_iommu_probe_property head;
    uint8_t subtype;
    uint8_t reserved[3];
    uint64_t start, end;
} __attribute__((packed));

/* Report whether an MSI property of the endpoint covers address. */
static test_result_t probe_doorbell(struct iommu_dma *iommu, uint64_t address, int *reserved)
{
    *reserved = 0;
    if (!virtio_pci_feature_offered(&iommu->iommu, VIRTIO_IOMMU_F_PROBE))
        return TEST_PASS;
    volatile struct virtio_iommu_config *config = iommu->iommu.device_cfg;
    uint32_t size = config->probe_size;
    uint32_t writable = size + sizeof(struct virtio_iommu_req_tail);
    if (PROBE_READABLE + writable > PAGE_SIZE)
        TSKIP("probe_size %u exceeds the request page", size);
    uint8_t *request = iommu_dma_clear_request(iommu);
    struct virtio_iommu_req_probe *probe = (void *)request;
    probe->head.type = VIRTIO_IOMMU_T_PROBE;
    probe->endpoint = iommu->endpoint;
    VV_TRY(iommu_dma_submit(iommu, request, PROBE_READABLE, writable));
    uint8_t *properties = request + PROBE_READABLE;
    if (properties[size] != VIRTIO_IOMMU_S_OK)
        TFAIL("PROBE returned status %u", properties[size]);
    for (uint32_t offset = 0; offset + sizeof(struct resv_mem) <= size;) {
        struct resv_mem property;
        memcpy(&property, properties + offset, sizeof(property));
        unsigned type = property.head.type & VIRTIO_IOMMU_PROBE_T_MASK;
        if (type == VIRTIO_IOMMU_PROBE_T_NONE)
            break;
        if (type == VIRTIO_IOMMU_PROBE_T_RESV_MEM && property.subtype == RESV_MEM_T_MSI &&
            address >= property.start && address <= property.end)
            *reserved = 1;
        offset += sizeof(property.head) + property.head.length;
    }
    return TEST_PASS;
}

static test_result_t deliver(struct msix_test *msix, struct iommu_dma *iommu)
{
    MSIX_CHECK(msix_activate(msix, 0, 0));
    MSIX_CHECK(msix_vector_mask(msix, 0, 0));
    uint64_t before[2];
    MSIX_CHECK(msix_counts(msix, before));
    MSIX_CHECK(msix_read(msix, 0));
    MSIX_CHECK(msix_expect(msix, before, 1));

    uint64_t doorbell = rig_mmio_read32(msix->table) |
                        (uint64_t)rig_mmio_read32(msix->table + 4) << 32;
    int reserved;
    VV_TRY(probe_doorbell(iommu, doorbell, &reserved));
    printf("vv-note doorbell 0x%llx %s\n", (unsigned long long)doorbell,
           reserved ? "has an MSI property" : "needs a mapping");
    VV_TRY(iommu_dma_attach(iommu));
    struct vring *ring = &msix->queue[0];
    void *pages[] = {ring->desc, ring->avail, ring->used, msix->header[0], msix->data[0],
                     msix->status[0]};
    for (unsigned i = 0; i < sizeof(pages) / sizeof(pages[0]); i++)
        VV_TRY(iommu_dma_identity(iommu, pages[i]));
    if (!reserved) {
        uint64_t page = doorbell & ~(uint64_t)(PAGE_SIZE - 1);
        VV_TRY(iommu_dma_map(iommu, page, page, VIRTIO_IOMMU_MAP_F_WRITE));
    }
    MSIX_CHECK(msix_counts(msix, before));
    MSIX_CHECK(msix_read(msix, 0));
    return msix_expect(msix, before, 1);
}

static test_result_t body(struct msix_test *msix)
{
    struct iommu_dma iommu;
    test_result_t result = iommu_dma_open(&iommu, msix->dev);
    if (result == TEST_PASS)
        result = deliver(msix, &iommu);
    return iommu_dma_close(&iommu, result);
}

static test_result_t test_msi_behind_iommu(struct virtio_dev *dev)
{
    return msix_run(dev, 1, body);
}

REGISTER_TEST_DEV(I0210, VIRTIO_PCI_DEVICE_BLK, test_msi_behind_iommu,
                  "MSI-X of a device behind virtio-iommu arrives",
                  VIRTIO_SPEC_V1_3, "5.13.6.8.1");
