/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 16.8 describes the direct virtual flush of a nested guest. */
#include "tlfs/nested.h"

TLFS_NESTED(TL1311)
{
    store(PAGE(0), MARK(0));
    store(PAGE(1), MARK(1));
    map(0, PAGE(0) | PTE_RW);
    invlpg(WINDOW(0));
    CHECK_EQ(load(WINDOW(0)), MARK(0));
    map(0, PAGE(1) | PTE_RW);
    CHECK_EQ(STATUS(flush_space(vp, read_cr3(), 0, 1)), 0);
    CHECK_EQ(load(WINDOW(0)), MARK(1));
    NESTED_CALL(1);
    CHECK_EQ(STATUS(flush_space(vp, read_cr3(), 0, 1)), 0);
    NESTED_CALL(2);
}

TLFS_GUEST(TL1311)
{
    SETUP_NESTED(TL1311);
    uint32_t regs[4];
    cpuid(0x4000000a, regs);
    if (!(regs[0] & 1 << 17))
        UNSUPPORTED();
    enable_direct_flush(vp, vmcs);
    store32(PARTITION_ASSIST, 1);
    /* The exit follows the finished flush. */
    EXPECT_EXIT(vmcs, EXIT_AFTER_FLUSH);
    EXPECT_CALL(vmcs, 1);
    store32(PARTITION_ASSIST, 0);
    EXPECT_CALL(vmcs, 2);
}

TLFS_PROGRAM_TEST(TL1311, .nested = true, .privileges = TLFS_ACCESS_APIC | TLFS_HV_ACCESS_HYPERCALL)

REGISTER_TLFS_TEST(TL1311, test,
                   "Lock count in the partition assist page causes the synthetic exit",
                   TLFS_SPEC_V6_0B, "16.8");
