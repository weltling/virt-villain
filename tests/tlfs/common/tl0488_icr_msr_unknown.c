/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 10.2.3 accesses the ICR high and ICR low registers of the APIC. */
#include "tlfs/program.h"

TLFS_GUEST(TL0488)
{
    apic_enable();
    SYNC();
    if (vp == 0)
        wrmsr(MSR_ICR, UINT64_C(0x77) << 56 | 0x4000 | VECTOR_A);
    SYNC();
    EXPECT_QUIET();
    CHECK_EQ(state->interrupts, 0);
}

TLFS_PROGRAM_TEST(TL0488, .vps = 2, .privileges = TLFS_ACCESS_APIC)

REGISTER_TLFS_TEST(TL0488, test,
                   "ICR MSR with an unknown destination reaches nobody",
                   TLFS_SPEC_V6_0B, "10.2.3");
