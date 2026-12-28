/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 16.8 describes the direct virtual flush of a nested guest. */
#include "tlfs/nested.h"

TLFS_NESTED(TL1302)
{
    store(PAGE(0), MARK(0));
    store(PAGE(1), MARK(1));
    map(0, PAGE(0) | PTE_RW);
    invlpg(WINDOW(0));
    CHECK_EQ(load(WINDOW(0)), MARK(0));
    map(0, PAGE(1) | PTE_RW);
    CHECK_EQ(STATUS(flush_space(vp, read_cr3(), 0, 1)), 0);
    CHECK_EQ(load(WINDOW(0)), MARK(1));
    flush_entry(vp, 0, WINDOW(0));
    store(PAGE(0), MARK(0));
    store(PAGE(1), MARK(1));
    map(0, PAGE(0) | PTE_RW);
    invlpg(WINDOW(0));
    CHECK_EQ(load(WINDOW(0)), MARK(0));
    map(0, PAGE(1) | PTE_RW);
    CHECK_EQ(STATUS(flush_list(vp, read_cr3(), 0, 1, 1)), 0);
    CHECK_EQ(load(WINDOW(0)), MARK(1));
    flush_input_ex(vp, 0, SET_SPARSE, 1, 1);
    store(PAGE(0), MARK(0));
    store(PAGE(1), MARK(1));
    map(0, PAGE(0) | PTE_RW);
    invlpg(WINDOW(0));
    CHECK_EQ(load(WINDOW(0)), MARK(0));
    map(0, PAGE(1) | PTE_RW);
    CHECK_EQ(STATUS(flush_space_ex(vp, 1)), 0);
    CHECK_EQ(load(WINDOW(0)), MARK(1));
    flush_input_ex(vp, 0, SET_SPARSE, 1, 1);
    store(INPUT(vp) + 40, WINDOW(0));
    store(PAGE(0), MARK(0));
    store(PAGE(1), MARK(1));
    map(0, PAGE(0) | PTE_RW);
    invlpg(WINDOW(0));
    CHECK_EQ(load(WINDOW(0)), MARK(0));
    map(0, PAGE(1) | PTE_RW);
    CHECK_EQ(STATUS(flush_list_ex(vp, 1, 1)), 0);
    CHECK_EQ(load(WINDOW(0)), MARK(1));
    NESTED_CALL(1);
}

TLFS_GUEST(TL1302)
{
    SETUP_NESTED(TL1302);
    uint32_t regs[4];
    cpuid(0x4000000a, regs);
    if (!(regs[0] & 1 << 17))
        UNSUPPORTED();
    enable_direct_flush(vp, vmcs);
    /* No flush leaves the nested guest. */
    EXPECT_CALL(vmcs, 1);
}

TLFS_PROGRAM_TEST(TL1302, .nested = true, .privileges = TLFS_ACCESS_APIC | TLFS_HV_ACCESS_HYPERCALL)

REGISTER_TLFS_TEST(TL1302, test,
                   "Nested flush calls complete without an exit",
                   TLFS_SPEC_V6_0B, "16.8");
