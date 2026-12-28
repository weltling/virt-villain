/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 7.8 lets the parent read and write the registers of a virtual processor. */
#include "tlfs/parent.h"

enum { CHECK_GUEST_VALUE = 0x40 };

/* One MSR with its register name and two valid values. The guest reads the table in RAM. */
struct entry {
    uint64_t msr, name, parent_value, guest_value;
};

static const struct entry entries[] = {
    {0xc0000080, MSHV_EFER, 0xd01, 0xd00},
    {0xc0000102, REG_KERNEL_GS, 0x1000, UINT64_C(0xffff800000001000)},
    {0x277, REG_PAT, UINT64_C(0x0007040600070406), UINT64_C(0x0007010600070106)},
    {0x174, REG_SYSENTER_CS, 0x10, 0x20},
    {0x176, REG_SYSENTER_EIP, 0x1000, UINT64_C(0xffff800000001000)},
    {0x175, REG_SYSENTER_ESP, 0x2000, UINT64_C(0xffff800000002000)},
    {0xc0000081, REG_STAR, UINT64_C(0x18000800000000), UINT64_C(0x28001000000000)},
    {0xc0000082, REG_LSTAR, 0x3000, UINT64_C(0xffff800000003000)},
    {0xc0000083, REG_CSTAR, 0x4000, UINT64_C(0xffff800000004000)},
    {0xc0000084, REG_SFMASK, 0x700, 0x300},
};

static test_result_t prepare(struct tlfs_parent *parent)
{
    memcpy(parent_memory(parent, PAGE(0)), entries, sizeof(entries));
    parent->data->shared[0] = sizeof(entries) / sizeof(*entries);
    return TEST_PASS;
}

static test_result_t call(struct tlfs_parent *parent, unsigned vp, unsigned code)
{
    const struct entry *entry = &entries[code % CHECK_GUEST_VALUE];
    if (code >= CHECK_GUEST_VALUE)
        return parent_expect(parent, vp, (uint32_t)entry->name, entry->guest_value);
    return parent_set(parent, vp, (uint32_t)entry->name, entry->parent_value);
}

TLFS_GUEST(TL0782)
{
    const volatile struct entry *entry = (void *)(uintptr_t)PAGE(0);
    for (unsigned i = 0; i < SHARED[0]; ++i, ++entry) {
        uint64_t before = rdmsr((uint32_t)entry->msr);
        PARENT_CALL(i);
        CHECK_EQ(rdmsr((uint32_t)entry->msr), entry->parent_value);
        wrmsr((uint32_t)entry->msr, entry->guest_value);
        PARENT_CALL(CHECK_GUEST_VALUE + i);
        wrmsr((uint32_t)entry->msr, before);
    }
}

TLFS_PROGRAM_TEST(TL0782, .call = call, .prepare = prepare)

REGISTER_TLFS_TEST(TL0782, test,
                   "System registers match their MSRs in both directions",
                   TLFS_SPEC_V6_0B, "7.8");
