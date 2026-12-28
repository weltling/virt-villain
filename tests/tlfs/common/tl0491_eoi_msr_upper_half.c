/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 10.2.3.1 ignores bits 63 to 32 of the value. */
#include "tlfs/program.h"

TLFS_GUEST(TL0491)
{
    apic_enable();
    state->eoi = TLFS_EOI_NONE;
    self_ipi(VECTOR_A);
    EXPECT_INTERRUPTS(1);
    CHECK_EQ(apic_in_service(VECTOR_A), 1);
    CHECK_FAULT(try_wrmsr(state, MSR_EOI, UINT64_C(0xffffffff00000000)), 0);
    CHECK_EQ(apic_in_service(VECTOR_A), 0);
}

TLFS_PROGRAM_TEST(TL0491, .privileges = TLFS_ACCESS_APIC)

REGISTER_TLFS_TEST(TL0491, test,
                   "EOI MSR ignores the upper half of the value",
                   TLFS_SPEC_V6_0B, "10.2.3.1");
