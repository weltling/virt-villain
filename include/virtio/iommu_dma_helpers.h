/* SPDX-License-Identifier: Apache-2.0 */
#ifndef VV_IOMMU_DMA_HELPERS_H
#define VV_IOMMU_DMA_HELPERS_H

#include "virtio/virtio_test.h"
#include "virtio/virtio_iommu.h"
#include "rig/pci.h"

/*
 * Program virtio-iommu from the guest harness so that device DMA goes
 * through a domain with chosen mappings. The IOMMU request queue itself
 * uses guest physical addresses.
 */
#define IOMMU_DMA_DOMAIN 1
#define IOMMU_DMA_RW (VIRTIO_IOMMU_MAP_F_READ | VIRTIO_IOMMU_MAP_F_WRITE)
#define IOMMU_DMA_FILL 0x5a

struct iommu_dma {
    struct virtio_dev iommu;
    struct vring queue;
    struct vring events;
    void *request;
    uint32_t endpoint;
    int open;
    int attached;
};

/* Send req, whose last writable bytes the device fills. */
static inline test_result_t iommu_dma_submit(struct iommu_dma *ctx, void *req,
                                             uint32_t readable, uint32_t writable)
{
    struct vring *ring = &ctx->queue;
    uint64_t phys = rig_virt_to_phys(req);
    vring_raw_set_desc(ring, 0, phys, readable, VRING_DESC_F_NEXT, 1);
    vring_raw_set_desc(ring, 1, phys + readable, writable, VRING_DESC_F_WRITE, 0);
    uint16_t previous = ring->used->idx;
    __sync_synchronize();
    vring_submit(ring, 0);
    virtio_pci_kick(&ctx->iommu, ring->queue);
    VV_TRY(vv_wait_used_one(ring, previous, 0, NULL, VV_TIMEOUT_MS));
    __sync_synchronize();
    return TEST_PASS;
}

static inline test_result_t iommu_dma_request(struct iommu_dma *ctx, void *req,
                                              uint32_t length, uint8_t *status)
{
    uint32_t readable = length - sizeof(struct virtio_iommu_req_tail);
    struct virtio_iommu_req_tail *tail = (void *)((uint8_t *)req + readable);
    tail->status = 0xff;
    VV_TRY(iommu_dma_submit(ctx, req, readable, sizeof(*tail)));
    *status = tail->status;
    return TEST_PASS;
}

/* The fixture uses the PCI requester ID as the virtio-iommu endpoint ID. */
static inline test_result_t iommu_pci_endpoint(const char *path, uint32_t *endpoint)
{
    unsigned segment, bus, slot, function;
    if (sscanf(pci_slot_bdf(path), "%x:%x:%x.%x", &segment, &bus, &slot,
               &function) != 4)
        TFAIL("cannot parse PCI address %s", path);
    *endpoint = bus << 8 | slot << 3 | function;
    return TEST_PASS;
}

static inline test_result_t iommu_blk_endpoint(uint32_t *endpoint)
{
    char path[256];
    if (virtio_pci_find_slot(VIRTIO_PCI_DEVICE_BLK, NULL, path, sizeof(path)) < 0)
        TSKIP("IOMMU test requires a virtio-blk endpoint");
    return iommu_pci_endpoint(path, endpoint);
}

/* Open virtio-iommu and derive the endpoint ID of dev from its BDF. */
static inline test_result_t iommu_dma_open(struct iommu_dma *ctx,
                                           struct virtio_dev *dev)
{
    memset(ctx, 0, sizeof(*ctx));
    if (!virtio_pci_feature_offered(dev, VIRTIO_F_ACCESS_PLATFORM))
        TSKIP("device is not behind a platform IOMMU");
    VV_TRY(iommu_pci_endpoint(dev->slot, &ctx->endpoint));
    if (virtio_pci_find(VIRTIO_PCI_DEVICE_IOMMU, &ctx->iommu) < 0)
        TSKIP("no virtio-iommu device");
    if (!virtio_pci_feature_offered(&ctx->iommu, VIRTIO_IOMMU_F_MAP_UNMAP))
        TSKIP("virtio-iommu does not offer MAP_UNMAP");
    unsigned __int128 wanted = (1ULL << VIRTIO_IOMMU_F_MAP_UNMAP) |
                               (1ULL << VIRTIO_IOMMU_F_INPUT_RANGE) |
                               (1ULL << VIRTIO_IOMMU_F_DOMAIN_RANGE) |
                               (1ULL << VIRTIO_IOMMU_F_PROBE) |
                               (1ULL << VIRTIO_IOMMU_F_BYPASS_CONFIG);
    if (virtio_pci_init_features(&ctx->iommu, wanted) < 0)
        TFAIL("virtio-iommu feature negotiation failed");
    ctx->open = 1;
    ctx->request = rig_alloc_pages(1);
    vring_alloc(&ctx->queue, 4);
    vring_attach(&ctx->iommu, &ctx->queue, 0);
    /* Some devices activate only once every queue is enabled. */
    if (ctx->iommu.common->num_queues > 1) {
        vring_alloc(&ctx->events, 4);
        vring_attach(&ctx->iommu, &ctx->events, 1);
    }
    ctx->iommu.common->device_status |= VIRTIO_STATUS_DRIVER_OK;
    __sync_synchronize();
    return TEST_PASS;
}

static inline void *iommu_dma_clear_request(struct iommu_dma *ctx)
{
    return memset(ctx->request, 0, PAGE_SIZE);
}

static inline test_result_t iommu_dma_attach_to(struct iommu_dma *ctx, uint32_t endpoint,
                                                uint32_t domain)
{
    struct virtio_iommu_req_attach *req = iommu_dma_clear_request(ctx);
    req->head.type = VIRTIO_IOMMU_T_ATTACH;
    req->domain = domain;
    req->endpoint = endpoint;
    uint8_t status;
    VV_TRY(iommu_dma_request(ctx, req, sizeof(*req), &status));
    if (status != VIRTIO_IOMMU_S_OK)
        TSKIP("ATTACH of endpoint 0x%x to domain %u returned status %u", endpoint,
              domain, status);
    return TEST_PASS;
}

static inline test_result_t iommu_dma_attach(struct iommu_dma *ctx)
{
    VV_TRY(iommu_dma_attach_to(ctx, ctx->endpoint, IOMMU_DMA_DOMAIN));
    ctx->attached = 1;
    return TEST_PASS;
}

static inline test_result_t iommu_dma_detach(struct iommu_dma *ctx, uint32_t endpoint,
                                             uint32_t domain)
{
    struct virtio_iommu_req_detach *req = iommu_dma_clear_request(ctx);
    req->head.type = VIRTIO_IOMMU_T_DETACH;
    req->domain = domain;
    req->endpoint = endpoint;
    uint8_t status;
    VV_TRY(iommu_dma_request(ctx, req, sizeof(*req), &status));
    if (status != VIRTIO_IOMMU_S_OK)
        TFAIL("DETACH of endpoint 0x%x from domain %u returned status %u", endpoint,
              domain, status);
    return TEST_PASS;
}

static inline test_result_t iommu_dma_map_in(struct iommu_dma *ctx, uint32_t domain,
                                             uint64_t iova, uint64_t phys, uint32_t flags)
{
    struct virtio_iommu_req_map *req = iommu_dma_clear_request(ctx);
    req->head.type = VIRTIO_IOMMU_T_MAP;
    req->domain = domain;
    req->virt_start = iova;
    req->virt_end = iova + PAGE_SIZE - 1;
    req->phys_start = phys;
    req->flags = flags;
    uint8_t status;
    VV_TRY(iommu_dma_request(ctx, req, sizeof(*req), &status));
    if (status != VIRTIO_IOMMU_S_OK)
        TFAIL("MAP of IOVA 0x%llx returned status %u",
              (unsigned long long)iova, status);
    return TEST_PASS;
}

static inline test_result_t iommu_dma_map(struct iommu_dma *ctx, uint64_t iova,
                                          uint64_t phys, uint32_t flags)
{
    return iommu_dma_map_in(ctx, IOMMU_DMA_DOMAIN, iova, phys, flags);
}

static inline test_result_t iommu_dma_unmap(struct iommu_dma *ctx,
                                            uint64_t iova)
{
    struct virtio_iommu_req_unmap *req = iommu_dma_clear_request(ctx);
    req->head.type = VIRTIO_IOMMU_T_UNMAP;
    req->domain = IOMMU_DMA_DOMAIN;
    req->virt_start = iova;
    req->virt_end = iova + PAGE_SIZE - 1;
    uint8_t status;
    VV_TRY(iommu_dma_request(ctx, req, sizeof(*req), &status));
    if (status != VIRTIO_IOMMU_S_OK)
        TFAIL("UNMAP of IOVA 0x%llx returned status %u",
              (unsigned long long)iova, status);
    return TEST_PASS;
}

/* Return in iova the first of count free pages that the device can address. */
static inline test_result_t iommu_dma_window(struct iommu_dma *ctx, unsigned count,
                                             uint64_t *iova)
{
    /* Without INPUT_RANGE the device accepts any IOVA. */
    volatile struct virtio_iommu_config *config = ctx->iommu.device_cfg;
    uint64_t start = 0, end = UINT64_MAX;
    if (virtio_pci_feature_offered(&ctx->iommu, VIRTIO_IOMMU_F_INPUT_RANGE)) {
        start = config->input_range.start;
        end = config->input_range.end;
    }
    /* Stay away from RAM and the 32 bit MMIO range, where a bypassing DMA could land. */
    *iova = 1ULL << 36;
    if (*iova < start || *iova + (uint64_t)count * PAGE_SIZE - 1 > end)
        TSKIP("IOMMU input range lacks room for the test IOVAs");
    return TEST_PASS;
}

/* Identity map a page that holds ring or request memory. */
static inline test_result_t iommu_dma_identity_in(struct iommu_dma *ctx,
                                                  uint32_t domain, void *page)
{
    uint64_t phys = rig_virt_to_phys(page) & ~(uint64_t)(PAGE_SIZE - 1);
    return iommu_dma_map_in(ctx, domain, phys, phys, IOMMU_DMA_RW);
}

static inline test_result_t iommu_dma_identity(struct iommu_dma *ctx,
                                               void *page)
{
    return iommu_dma_identity_in(ctx, IOMMU_DMA_DOMAIN, page);
}

/* A page that shows every write of the device. */
static inline uint8_t *iommu_dma_page(void)
{
    return memset(rig_alloc_pages(1), IOMMU_DMA_FILL, PAGE_SIZE);
}

static inline int iommu_dma_untouched(const uint8_t *page)
{
    for (unsigned i = 0; i < PAGE_SIZE; i++)
        if (page[i] != IOMMU_DMA_FILL)
            return 0;
    return 1;
}

/* Wait for used->idx to leave previous. Return whether it did. */
static inline int iommu_dma_completed(struct vring *ring, uint16_t previous)
{
    for (int i = 0; i < VV_TIMEOUT_MS; i++) {
        __sync_synchronize();
        if (ring->used->idx != previous)
            return 1;
        usleep(1000);
    }
    return 0;
}

/* A block device whose requests use ring slots 0 to 2. */
struct iommu_blk {
    struct virtio_dev *dev;
    struct vring *ring;
    struct virtio_blk_outhdr *header;
    uint8_t *status;
};

static inline struct iommu_blk iommu_blk_setup(struct virtio_dev *dev, struct vring *ring)
{
    return (struct iommu_blk){ .dev = dev, .ring = ring,
                               .header = blk_hdr(VIRTIO_BLK_T_IN, 0),
                               .status = rig_alloc_pages(1) };
}

/* Identity map the rings, header and status of blk. */
static inline test_result_t iommu_blk_identity(struct iommu_dma *ctx, struct iommu_blk *blk)
{
    VV_TRY(iommu_dma_identity(ctx, blk->ring->desc));
    VV_TRY(iommu_dma_identity(ctx, blk->ring->avail));
    VV_TRY(iommu_dma_identity(ctx, blk->ring->used));
    VV_TRY(iommu_dma_identity(ctx, blk->header));
    return iommu_dma_identity(ctx, blk->status);
}

/* Read length bytes from sector into the DMA address addr. Return whether it succeeded. */
static inline int iommu_blk_read(struct iommu_blk *blk, uint64_t sector, uint64_t addr,
                                 uint32_t length)
{
    struct vring *ring = blk->ring;
    blk->header->sector = sector;
    *blk->status = 0xff;
    vv_desc(ring, 0, blk->header, sizeof(*blk->header), VRING_DESC_F_NEXT, 1);
    vring_raw_set_desc(ring, 1, addr, length, VRING_DESC_F_NEXT | VRING_DESC_F_WRITE, 2);
    vv_desc(ring, 2, blk->status, 1, VRING_DESC_F_WRITE, 0);
    uint16_t previous = ring->used->idx;
    __sync_synchronize();
    vring_submit(ring, 0);
    virtio_pci_kick(blk->dev, ring->queue);
    return iommu_dma_completed(ring, previous) && *blk->status == VIRTIO_BLK_S_OK;
}

/* virtio-rng as a second device behind the IOMMU. */
struct iommu_rng {
    struct virtio_dev dev;
    struct vring ring;
    uint32_t endpoint;
    int open;
};

static inline test_result_t iommu_rng_open(struct iommu_rng *rng)
{
    memset(rng, 0, sizeof(*rng));
    if (virtio_pci_find(VIRTIO_PCI_DEVICE_RNG, &rng->dev) < 0)
        TSKIP("no virtio-rng device");
    if (!virtio_pci_feature_offered(&rng->dev, VIRTIO_F_ACCESS_PLATFORM))
        TSKIP("virtio-rng is not behind a platform IOMMU");
    VV_TRY(iommu_pci_endpoint(rng->dev.slot, &rng->endpoint));
    if (virtio_pci_init(&rng->dev) < 0)
        TFAIL("virtio-rng initialization failed");
    rng->open = 1;
    vring_alloc(&rng->ring, 4);
    vring_attach(&rng->dev, &rng->ring, 0);
    rng->dev.common->device_status |= VIRTIO_STATUS_DRIVER_OK;
    __sync_synchronize();
    return TEST_PASS;
}

static inline test_result_t iommu_rng_identity(struct iommu_dma *ctx, struct iommu_rng *rng,
                                               uint32_t domain)
{
    VV_TRY(iommu_dma_identity_in(ctx, domain, rng->ring.desc));
    VV_TRY(iommu_dma_identity_in(ctx, domain, rng->ring.avail));
    return iommu_dma_identity_in(ctx, domain, rng->ring.used);
}

/* Fill 256 bytes at the DMA address addr. Return whether the request completed. */
static inline int iommu_rng_fill(struct iommu_rng *rng, uint64_t addr)
{
    struct vring *ring = &rng->ring;
    vring_raw_set_desc(ring, 0, addr, 256, VRING_DESC_F_WRITE, 0);
    uint16_t previous = ring->used->idx;
    __sync_synchronize();
    vring_submit(ring, 0);
    virtio_pci_kick(&rng->dev, ring->queue);
    return iommu_dma_completed(ring, previous);
}

static inline void iommu_rng_close(struct iommu_rng *rng)
{
    if (rng->open)
        virtio_pci_reset(&rng->dev);
}

/* Reset virtio-iommu, which removes domains and mappings. */
static inline test_result_t iommu_dma_close(struct iommu_dma *ctx,
                                            test_result_t result)
{
    if (ctx->open) {
        virtio_pci_reset(&ctx->iommu);
        if (ctx->iommu.common->device_status != 0)
            return TEST_FAIL;
    }
    return result;
}

#endif
