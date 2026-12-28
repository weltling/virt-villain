/* SPDX-License-Identifier: Apache-2.0 */
/*
 * TLFS 6.0b section 7.5 returns from the read when an interrupt or another event ends the idle
 * state.
 */
#include "tlfs/program.h"

TLFS_GUEST(TL0591)
{
    apic_enable();
    self_ipi(VECTOR_A);
    WAIT(apic_pending(VECTOR_A));
    uint64_t start = rdmsr(MSR_CLOCK);
    rdmsr(MSR_GUEST_IDLE);
    CHECK_LT(rdmsr(MSR_CLOCK) - start, 1000 * MS);
    CHECK_EQ(state->interrupts, 0);
    EXPECT_INTERRUPTS(1);
}

TLFS_PROGRAM_TEST(TL0591, .privileges = TLFS_ACCESS_GUEST_IDLE | TLFS_ACCESS_CLOCK)

REGISTER_TLFS_TEST(TL0591, test,
                   "Guest idle returns at once with a pending interrupt",
                   TLFS_SPEC_V6_0B, "7.5");
