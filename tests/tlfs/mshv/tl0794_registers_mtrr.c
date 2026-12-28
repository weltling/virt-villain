/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 7.8 lets the parent read and write the registers of a virtual processor. */
#include "tlfs/parent.h"

enum { CHECK_GUEST_VALUE = 0x40 };

/* One MSR with its register name and two valid values. The guest reads the table in RAM. */
struct entry {
    uint64_t msr, name, parent_value, guest_value;
};

static const struct entry entries[] = {
    {0x2ff, REG_MTRR_DEFAULT, 0xc00, 0},
    {0x200, REG_MTRR_BASE0, 0x200006, 0},
    {0x201, REG_MTRR_MASK0, UINT64_C(0x3fffe00800), 0},
    {0x250, REG_MTRR_FIX64K, UINT64_C(0x0606060606060606), 0},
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
        return parent_expect(parent, vp, (uint32_t)entry->name, parent->data->shared[1]);
    return parent_set(parent, vp, (uint32_t)entry->name, entry->parent_value);
}

TLFS_GUEST(TL0794)
{
    const volatile struct entry *entry = (void *)(uintptr_t)PAGE(0);
    for (unsigned i = 0; i < SHARED[0]; ++i, ++entry) {
        uint64_t before, ignored;
        if (try_rdmsr(state, (uint32_t)entry->msr, &before))
            UNSUPPORTED();
        PARENT_CALL(i);
        CHECK_FAULT(try_rdmsr(state, (uint32_t)entry->msr, &ignored), 0);
        CHECK_EQ(ignored, entry->parent_value);
        wrmsr((uint32_t)entry->msr, before);
        SHARED[1] = before;
        PARENT_CALL(CHECK_GUEST_VALUE + i);
    }
}

TLFS_PROGRAM_TEST(TL0794, .call = call, .prepare = prepare)

REGISTER_TLFS_TEST(TL0794, test,
                   "MTRR registers match their MSRs in both directions",
                   TLFS_SPEC_V6_0B, "7.8");
