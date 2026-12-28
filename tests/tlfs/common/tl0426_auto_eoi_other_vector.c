/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 11.8 ends only the interrupt of the SINT with AutoEOI. */
#include "tlfs/program.h"

TLFS_GUEST(TL0426)
{
    synic_enable(PAGE(0));
    state->eoi = TLFS_EOI_NONE;
    self_ipi(VECTOR_A);
    EXPECT_INTERRUPTS(1);
    wrmsr(MSR_SINT(1), SINT_AUTO_EOI | VECTOR_B);
    timer_start(0, 1, 0);
    EXPECT_INTERRUPTS(2);
    CHECK_EQ(state->vectors[1], VECTOR_B);
    CHECK_EQ(apic_in_service(VECTOR_A), 1);
    CHECK_EQ(apic_in_service(VECTOR_B), 0);
}

TLFS_PROGRAM_TEST(TL0426, .privileges = SYNIC_TIMERS)

REGISTER_TLFS_TEST(TL0426, test,
                   "AutoEOI does not end an unrelated interrupt in service",
                   TLFS_SPEC_V6_0B, "11.8");
