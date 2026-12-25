/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 10.2.3 writes the APIC ICR registers through this MSR. */
#include "tlfs/program.h"

TLFS_GUEST(TL0261)
{
    apic_enable();
    wrmsr(MSR_ICR, 0x44000 | VECTOR_A);
    EXPECT_INTERRUPTS(1);
    CHECK_EQ(state->vectors[0], VECTOR_A);
}

TLFS_PROGRAM_TEST(TL0261, .privileges = TLFS_ACCESS_APIC)

REGISTER_TLFS_TEST(TL0261, test, "ICR MSR write sends a self IPI",
                   TLFS_SPEC_V6_0B, "10.2.3");
