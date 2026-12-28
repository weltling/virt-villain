/* SPDX-License-Identifier: Apache-2.0 */
/*
 * TLFS 6.0b section 10.5 describes an interrupt that the call sends to the APICs of the selected
 * VPs.
 */
#include "tlfs/program.h"

TLFS_GUEST(TL0469)
{
    apic_enable();
    ENABLE_HYPERCALLS();
    state->eoi = TLFS_EOI_NONE;
    CHECK_EQ(STATUS(cluster_ipi(VECTOR_B, 1)), 0);
    EXPECT_INTERRUPTS(1);
    CHECK_EQ(STATUS(cluster_ipi(VECTOR_A, 1)), 0);
    EXPECT_QUIET();
    apic_write(APIC_EOI, 0);
    EXPECT_INTERRUPTS(2);
    CHECK_EQ(state->vectors[1], VECTOR_A);
}

TLFS_PROGRAM_TEST(TL0469, .privileges = TLFS_HV_ACCESS_HYPERCALL,
                  .hypercalls = TLFS_CALL_CLUSTER_IPI)

REGISTER_TLFS_TEST(TL0469, test,
                   "IPI of lower priority waits for EOI",
                   TLFS_SPEC_V6_0B, "10.5");
