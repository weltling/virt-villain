/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 16.8 describes the direct virtual flush of a nested guest. */
#include "tlfs/nested.h"

TLFS_NESTED(TL1307)
{
    if (vp == 1) {
        for (uint64_t round = 0; !SHARED[1];) {
            round = SHARED[0];
            CHECK_GE(load(WINDOW(0)), round);
        }
    } else {
        for (uint64_t round = 1; round <= 1000; ++round) {
            store(PAGE(round & 3), round);
            map(0, PAGE(round & 3) | PTE_RW);
            CHECK_EQ(STATUS(flush_space(vp, read_cr3(), 0, 3)), 0);
            SHARED[0] = round;
        }
        SHARED[1] = 1;
    }
    NESTED_CALL(1);
}

TLFS_GUEST(TL1307)
{
    SETUP_NESTED(TL1307);
    uint32_t regs[4];
    cpuid(0x4000000a, regs);
    if (!(regs[0] & 1 << 17))
        UNSUPPORTED();
    enable_direct_flush(vp, vmcs);
    if (vp == 0)
        map(0, PAGE(0) | PTE_RW);
    SYNC();
    EXPECT_CALL(vmcs, 1);
    SYNC();
}

TLFS_PROGRAM_TEST(TL1307, .nested = true, .privileges = TLFS_ACCESS_APIC | TLFS_HV_ACCESS_HYPERCALL,
                  .vps = 2)

REGISTER_TLFS_TEST(TL1307, test,
                   "Nested flush reaches the nested VP on the other VP",
                   TLFS_SPEC_V6_0B, "16.8");
