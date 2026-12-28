/* SPDX-License-Identifier: Apache-2.0 */
#include <stdio.h>
#include <sys/mman.h>

#include "tlfs/parent.h"

enum {
    CALL_INSTALL_INTERCEPT = 0x004d, CALL_TRANSLATE = 0x0052, CALL_ASSERT_INTERRUPT = 0x0094,
    /* These calls place a message or an event flag directly in the SynIC of a child VP. */
    CALL_SIGNAL_EVENT_DIRECT = 0x00c0, CALL_POST_MESSAGE_DIRECT = 0x00c1,
};
/* Status of a call that the driver rejected without a hypercall. */
#define NO_STATUS UINT16_MAX

uint16_t parent_hypercall(struct tlfs_parent *parent, int vp, uint16_t code, uint16_t reps,
                          const void *input, size_t input_size, void *output,
                          size_t output_size)
{
    struct mshv_root_hvcall call = {
        .code = code, .reps = reps, .in_sz = (uint16_t)input_size,
        .out_sz = (uint16_t)output_size, .in_ptr = (uintptr_t)input,
        .out_ptr = (uintptr_t)output,
    };
    int fd = vp < 0 ? parent->partition : parent->vps[vp];
    if (ioctl(fd, MSHV_ROOT_HVCALL, &call) != 0 && !call.status) {
        perror("MSHV_ROOT_HVCALL");
        return NO_STATUS;
    }
    return call.status;
}

uint16_t parent_write_value(struct tlfs_parent *parent, unsigned vp, uint32_t name,
                            union hv_register_value value)
{
    struct {
        struct hv_vp_register_header header;
        struct hv_register_assoc reg;
    } input = {.header.vp_index = vp, .reg = {.name = name, .value = value}};
    return parent_hypercall(parent, (int)vp, HVCALL_SET_VP_REGISTERS, 1, &input, sizeof(input),
                            NULL, 0);
}

uint16_t parent_write(struct tlfs_parent *parent, unsigned vp, uint32_t name, uint64_t value)
{
    return parent_write_value(parent, vp, name, (union hv_register_value){.words = {value}});
}

test_result_t parent_set_value(struct tlfs_parent *parent, unsigned vp, uint32_t name,
                               union hv_register_value value)
{
    uint16_t status = parent_write_value(parent, vp, name, value);
    if (status)
        TFAIL("VP%u register 0x%x rejects 0x%" PRIx64 ": status=0x%x", vp, name, value.reg64,
              status);
    return TEST_PASS;
}

test_result_t parent_set(struct tlfs_parent *parent, unsigned vp, uint32_t name, uint64_t value)
{
    return parent_set_value(parent, vp, name, (union hv_register_value){.words = {value}});
}

test_result_t parent_get_value(struct tlfs_parent *parent, unsigned vp, uint32_t name,
                               union hv_register_value *value)
{
    struct {
        struct hv_vp_register_header header;
        uint32_t name;
    } input = {.header.vp_index = vp, .name = name};
    uint16_t status = parent_hypercall(parent, (int)vp, HVCALL_GET_VP_REGISTERS, 1, &input,
                                       sizeof(input.header) + sizeof(input.name), value,
                                       sizeof(*value));
    if (status)
        TFAIL("VP%u register 0x%x cannot be read: status=0x%x", vp, name, status);
    return TEST_PASS;
}

test_result_t parent_get(struct tlfs_parent *parent, unsigned vp, uint32_t name, uint64_t *value)
{
    union hv_register_value result;
    PARENT_TRY(parent_get_value(parent, vp, name, &result));
    *value = result.reg64;
    return TEST_PASS;
}

test_result_t parent_expect(struct tlfs_parent *parent, unsigned vp, uint32_t name,
                            uint64_t expected)
{
    uint64_t actual;
    PARENT_TRY(parent_get(parent, vp, name, &actual));
    if (actual != expected)
        TFAIL("VP%u register 0x%x: actual=0x%" PRIx64 " expected=0x%" PRIx64, vp, name, actual,
              expected);
    return TEST_PASS;
}

uint16_t parent_intercept(struct tlfs_parent *parent, enum parent_intercept_type type,
                          uint32_t access, uint64_t parameter)
{
    struct {
        uint64_t partition;
        uint32_t access, type;
        uint64_t parameter;
    } input = {.access = access, .type = type, .parameter = parameter};
    return parent_hypercall(parent, -1, CALL_INSTALL_INTERCEPT, 0, &input, sizeof(input), NULL,
                            0);
}

test_result_t parent_skip(struct tlfs_parent *parent, unsigned vp,
                          const struct parent_message *message)
{
    return parent_set(parent, vp, MSHV_RIP, message->header.rip + INSTRUCTION_LENGTH(message));
}

static const uint32_t saved_registers[] = {
    MSHV_CR0, MSHV_CR3, MSHV_CR4, MSHV_EFER, MSHV_CS, MSHV_SS, MSHV_DS, MSHV_ES, MSHV_FS, MSHV_GS,
    MSHV_LDTR, MSHV_TR, MSHV_IDTR, MSHV_RSP, MSHV_RIP, MSHV_RFLAGS,
};
_Static_assert(sizeof(saved_registers) / sizeof(*saved_registers) ==
               sizeof(((struct parent_state *)0)->values) / sizeof(union hv_register_value),
               "saved register count");

test_result_t parent_save(struct tlfs_parent *parent, unsigned vp, struct parent_state *state)
{
    for (unsigned i = 0; i < sizeof(saved_registers) / sizeof(*saved_registers); ++i)
        PARENT_TRY(parent_get_value(parent, vp, saved_registers[i], &state->values[i]));
    return TEST_PASS;
}

test_result_t parent_restore(struct tlfs_parent *parent, unsigned vp,
                             const struct parent_state *state)
{
    for (unsigned i = 0; i < sizeof(saved_registers) / sizeof(*saved_registers); ++i)
        PARENT_TRY(parent_set_value(parent, vp, saved_registers[i], state->values[i]));
    return TEST_PASS;
}

test_result_t parent_enter(struct tlfs_parent *parent, unsigned vp, enum parent_mode mode,
                           uint64_t cr3, uint64_t rip)
{
    const uint32_t data[] = {MSHV_SS, MSHV_DS, MSHV_ES, MSHV_FS, MSHV_GS};
    bool small = mode <= MODE_V86, paging = mode >= MODE_PAGING32, lma = mode >= MODE_COMPATIBILITY;
    uint16_t dpl = mode == MODE_V86 ? 0x60 : 0;
    uint16_t selector = small ? (uint16_t)(rip >> 4) : 0x08;
    uint64_t base = small ? (uint64_t)selector << 4 : 0;
    union hv_register_value code = {.segment = {
        .base = base, .limit = small ? 0xffff : UINT32_MAX, .selector = selector,
        .attributes = (uint16_t)((mode == MODE_V86 ? 0x93 : 0x9b) | dpl |
                                 (small ? 0 : mode == MODE_LONG ? 0xa000 : 0xc000)),
    }};
    union hv_register_value segment = {.segment = {
        .base = base, .limit = small ? 0xffff : UINT32_MAX,
        .selector = small ? selector : 0x10,
        .attributes = (uint16_t)(0x93 | dpl | (small ? 0 : 0xc000)),
    }};
    PARENT_TRY(parent_set(parent, vp, MSHV_CR0, (paging ? UINT64_C(0x80010000) : 0) |
                          (mode == MODE_REAL ? 0x30 : 0x31)));
    PARENT_TRY(parent_set(parent, vp, MSHV_CR3, cr3));
    /* PSE, PAE, OSFXSR and OSXMMEXCPT. */
    PARENT_TRY(parent_set(parent, vp, MSHV_CR4, mode == MODE_PAGING32 ? 0x610 : 0x620));
    PARENT_TRY(parent_set(parent, vp, MSHV_EFER, lma ? 0xd00 : 0x800));
    PARENT_TRY(parent_set_value(parent, vp, MSHV_CS, code));
    for (unsigned i = 0; i < sizeof(data) / sizeof(*data); ++i)
        PARENT_TRY(parent_set_value(parent, vp, data[i], segment));
    /* Virtual 8086 mode gets IOPL 3, so that it can use ports. */
    PARENT_TRY(parent_set(parent, vp, MSHV_RFLAGS, mode == MODE_V86 ? 0x23002 : 2));
    return parent_set(parent, vp, MSHV_RIP, rip - base);
}

void *parent_memory(struct tlfs_parent *parent, uint64_t gpa)
{
    return parent->memory + gpa - TLFS_STATE_BASE;
}

uint8_t *parent_map(struct tlfs_parent *parent, uint64_t gpa, unsigned access)
{
    struct mshv_user_mem_region *page = parent->pages;
    while (page->size && page->guest_pfn != gpa / TLFS_STATE_PAGE)
        if (++page == parent->pages + PARENT_PAGES)
            return NULL;
    if (page->size) {
        uint8_t flags = page->flags;
        page->flags = 1U << MSHV_SET_MEM_BIT_UNMAP;
        if (ioctl(parent->partition, MSHV_SET_GUEST_MEMORY, page) != 0) {
            perror("unmap parent page");
            page->flags = flags;
            return NULL;
        }
    } else {
        void *memory = mmap(NULL, TLFS_STATE_PAGE, PROT_READ | PROT_WRITE,
                            MAP_SHARED | MAP_ANONYMOUS, -1, 0);
        if (memory == MAP_FAILED)
            return NULL;
        page->userspace_addr = (uintptr_t)memory;
        page->guest_pfn = gpa / TLFS_STATE_PAGE;
    }
    page->size = TLFS_STATE_PAGE;
    page->flags = (uint8_t)((access & ACCESS_WRITE ? 1U << MSHV_SET_MEM_BIT_WRITABLE : 0) |
                            (access & ACCESS_EXECUTE ? 1U << MSHV_SET_MEM_BIT_EXECUTABLE : 0));
    if (ioctl(parent->partition, MSHV_SET_GUEST_MEMORY, page) != 0) {
        perror("map parent page");
        munmap((void *)(uintptr_t)page->userspace_addr, TLFS_STATE_PAGE);
        page->size = 0;
        return NULL;
    }
    return (uint8_t *)(uintptr_t)page->userspace_addr;
}

test_result_t parent_unmap_all(struct tlfs_parent *parent)
{
    test_result_t result = TEST_PASS;
    for (unsigned i = 0; i < PARENT_PAGES; ++i) {
        struct mshv_user_mem_region *page = &parent->pages[i];
        if (!page->size)
            continue;
        page->flags = 1U << MSHV_SET_MEM_BIT_UNMAP;
        if (ioctl(parent->partition, MSHV_SET_GUEST_MEMORY, page) != 0 ||
            munmap((void *)(uintptr_t)page->userspace_addr, TLFS_STATE_PAGE) != 0) {
            perror("release parent page");
            result = TEST_INFRA;
        }
        page->size = 0;
    }
    return result;
}

uint16_t parent_assert(struct tlfs_parent *parent, uint64_t control, uint64_t destination,
                       uint32_t vector)
{
    struct {
        uint64_t partition, control, destination;
        uint32_t vector, vtl;
    } input = {.control = control, .destination = destination, .vector = vector};
    return parent_hypercall(parent, -1, CALL_ASSERT_INTERRUPT, 0, &input, sizeof(input), NULL, 0);
}

uint16_t parent_translate(struct tlfs_parent *parent, unsigned vp, uint64_t gva, uint64_t flags,
                          struct hv_output_translate_gva *output)
{
    struct hv_input_translate_gva input = {
        .vp_index = vp, .flags = flags, .gva_page = gva / TLFS_STATE_PAGE,
    };
    memset(output, 0, sizeof(*output));
    return parent_hypercall(parent, (int)vp, CALL_TRANSLATE, 0, &input, sizeof(input), output,
                            sizeof(*output));
}

uint16_t parent_post(struct tlfs_parent *parent, unsigned vp, unsigned sint, uint32_t type,
                     unsigned size)
{
    struct {
        uint64_t partition;
        uint32_t vp;
        uint8_t vtl, padding[3];
        uint32_t sint;
        uint8_t message[256];
        uint32_t padding2;
    } __attribute__((packed)) input = {.vp = vp, .sint = sint};
    const uint64_t port = HOST_MESSAGE_PORT;
    memcpy(input.message, &type, sizeof(type));
    input.message[4] = (uint8_t)size;
    memcpy(input.message + 8, &port, sizeof(port));
    for (unsigned i = 0; i < size && i < 240; ++i)
        input.message[16 + i] = (uint8_t)(16 + i);
    return parent_hypercall(parent, -1, CALL_POST_MESSAGE_DIRECT, 0, &input, sizeof(input), NULL,
                            0);
}

uint16_t parent_signal(struct tlfs_parent *parent, unsigned vp, unsigned sint, unsigned flag)
{
    struct {
        uint64_t partition;
        uint32_t vp;
        uint8_t vtl, sint;
        uint16_t flag;
    } __attribute__((packed)) input = {
        .vp = vp, .sint = (uint8_t)sint, .flag = (uint16_t)flag,
    };
    uint64_t output = 0;
    return parent_hypercall(parent, -1, CALL_SIGNAL_EVENT_DIRECT, 0, &input, sizeof(input),
                            &output, sizeof(output));
}
