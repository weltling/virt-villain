/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 10.2.3 accesses the ICR high and ICR low registers of the APIC. */
#include "tlfs/program.h"

TLFS_GUEST(TL0486)
{
    apic_enable();
    SYNC();
    if (vp == 0)
        wrmsr(MSR_ICR, 0x84000 | VECTOR_A);
    EXPECT_INTERRUPTS(1);
    SYNC();
}

TLFS_PROGRAM_TEST(TL0486, .vps = 2, .privileges = TLFS_ACCESS_APIC)

REGISTER_TLFS_TEST(TL0486, test,
                   "ICR MSR broadcasts to all including self",
                   TLFS_SPEC_V6_0B, "10.2.3");
