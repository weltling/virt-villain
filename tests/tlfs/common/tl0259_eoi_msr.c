/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 10.2.3 writes the APIC EOI register through this MSR. */
#include "tlfs/program.h"

TLFS_GUEST(TL0259)
{
    apic_enable();
    state->eoi = TLFS_EOI_NONE;
    self_ipi(VECTOR_A);
    EXPECT_INTERRUPTS(1);
    CHECK_EQ(apic_in_service(VECTOR_A), 1);
    wrmsr(MSR_EOI, 0);
    CHECK_EQ(apic_in_service(VECTOR_A), 0);
}

TLFS_PROGRAM_TEST(TL0259, .privileges = TLFS_ACCESS_APIC)

REGISTER_TLFS_TEST(TL0259, test, "EOI MSR write takes the vector out of service",
                   TLFS_SPEC_V6_0B, "10.2.3");
