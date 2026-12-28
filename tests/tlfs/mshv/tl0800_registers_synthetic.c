/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 3.13 lets the parent read and write the registers of a virtual processor. */
#include "tlfs/parent.h"

/* One MSR with its register name and two valid values. The guest reads the table in RAM. */
struct entry {
    uint64_t msr, name, parent_value, guest_value;
};

static const struct entry entries[] = {
    {MSR_GUEST_OS_ID, MSHV_GUEST_OS_ID, 0, 0},
    {MSR_HYPERCALL, REG_HYPERCALL, 0, 0},
    {MSR_VP_INDEX, MSHV_VP_INDEX, 0, 0},
    {MSR_TSC_PAGE, REG_TSC_PAGE, 0, 0},
    {MSR_TPR, REG_TPR, 0, 0},
    {MSR_SIMP, REG_SIMP, 0, 0},
    {MSR_SIEFP, REG_SIEFP, 0, 0},
    {MSR_SCONTROL, REG_SCONTROL, 0, 0},
    {MSR_SVERSION, REG_SVERSION, 0, 0},
    {MSR_SINT(0), REG_SINT0, 0, 0},
    {MSR_SINT(1), REG_SINT0 + 1, 0, 0},
    {MSR_SINT(15), REG_SINT0 + 15, 0, 0},
    {MSR_TIMER_CONFIG(0), REG_TIMER_CONFIG0, 0, 0},
    {MSR_TIMER_COUNT(0), REG_TIMER_COUNT0, 0, 0},
    {MSR_TIMER_COUNT(3), REG_TIMER_COUNT0 + 6, 0, 0},
};

static test_result_t prepare(struct tlfs_parent *parent)
{
    memcpy(parent_memory(parent, PAGE(0)), entries, sizeof(entries));
    parent->data->shared[0] = sizeof(entries) / sizeof(*entries);
    return TEST_PASS;
}

static test_result_t call(struct tlfs_parent *parent, unsigned vp, unsigned code)
{
    (void)code;
    const uint64_t *values = parent_memory(parent, PAGE(1));
    for (unsigned i = 0; i < sizeof(entries) / sizeof(*entries); ++i)
        PARENT_TRY(parent_expect(parent, vp, (uint32_t)entries[i].name, values[i]));
    return TEST_PASS;
}

TLFS_GUEST(TL0800)
{
    const volatile struct entry *entry = (void *)(uintptr_t)PAGE(0);
    ENABLE_HYPERCALLS();
    apic_enable();
    wrmsr(MSR_SIMP, PAGE(2) | ENABLE);
    wrmsr(MSR_SIEFP, PAGE(3) | ENABLE);
    wrmsr(MSR_SCONTROL, ENABLE);
    wrmsr(MSR_TSC_PAGE, PAGE(4) | ENABLE);
    wrmsr(MSR_TPR, 0x20);
    for (unsigned i = 0; i < 16; ++i)
        wrmsr(MSR_SINT(i), SINT_MASKED | (VECTOR_A + i));
    for (unsigned i = 0; i < 4; ++i)
        wrmsr(MSR_TIMER_COUNT(i), 0x1000 + i);
    for (unsigned i = 0; i < SHARED[0]; ++i, ++entry)
        store(PAGE(1) + 8 * i, rdmsr((uint32_t)entry->msr));
    PARENT_CALL(0);
}

TLFS_PROGRAM_TEST(TL0800,
                  .privileges = SYNIC_TIMERS | TLFS_HV_ACCESS_HYPERCALL | TLFS_ACCESS_APIC |
                                TLFS_ACCESS_TSC_PAGE, .call = call, .prepare = prepare)

REGISTER_TLFS_TEST(TL0800, test,
                   "Synthetic registers match their MSRs",
                   TLFS_SPEC_V6_0B, "3.13");
