/* SPDX-License-Identifier: Apache-2.0 */
/*
 * TLFS 6.0b section 10.5 describes an interrupt that the call sends to the APICs of the selected
 * VPs.
 */
#include "tlfs/program.h"

TLFS_GUEST(TL0473)
{
    ENABLE_HYPERCALLS();
    SETUP_SINT1();
    CHECK_EQ(STATUS(cluster_ipi(VECTOR_A + 1, 1)), 0);
    timer_start(0, 1, 0);
    WAIT(apic_pending(VECTOR_A) && apic_pending(VECTOR_A + 1));
    EXPECT_INTERRUPTS(2);
    CHECK_EQ(state->vectors[0], VECTOR_A + 1);
    CHECK_EQ(state->vectors[1], VECTOR_A);
}

TLFS_PROGRAM_TEST(TL0473, .privileges = SYNIC_TIMERS | TLFS_HV_ACCESS_HYPERCALL,
                  .hypercalls = TLFS_CALL_CLUSTER_IPI)

REGISTER_TLFS_TEST(TL0473, test,
                   "IPI and timer interrupt of one priority class are both taken",
                   TLFS_SPEC_V6_0B, "10.5");
