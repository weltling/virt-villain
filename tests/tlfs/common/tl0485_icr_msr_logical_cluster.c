/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 10.2.3 accesses the ICR high and ICR low registers of the APIC. */
#include "tlfs/program.h"

TLFS_GUEST(TL0485)
{
    /* Both VPs are members of cluster 2. */
    enum { APIC_LDR = 0xd0, APIC_DFR = 0xe0, LOGICAL = 0x800 };
    apic_enable();
    apic_write(APIC_DFR, 0x0fffffff);
    apic_write(APIC_LDR, 0x21000000 + (vp << 24));
    SYNC();
    if (vp == 0) {
        wrmsr(MSR_ICR, UINT64_C(0x22) << 56 | 0x4000 | LOGICAL | VECTOR_A);
        wrmsr(MSR_ICR, UINT64_C(0x23) << 56 | 0x4000 | LOGICAL | VECTOR_B);
    }
    SYNC();
    EXPECT_INTERRUPTS(vp + 1);
    CHECK_EQ(state->vectors[0], VECTOR_B);
    CHECK_EQ(state->vectors[1], vp ? VECTOR_A : 0);
}

TLFS_PROGRAM_TEST(TL0485, .vps = 2, .privileges = TLFS_ACCESS_APIC)

REGISTER_TLFS_TEST(TL0485, test,
                   "ICR MSR sends to a logical destination in cluster mode",
                   TLFS_SPEC_V6_0B, "10.2.3");
