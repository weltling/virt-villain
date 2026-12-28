/* SPDX-License-Identifier: Apache-2.0 */
/*
 * TLFS 6.0b section 10.5 describes an interrupt that the call sends to the APICs of the selected
 * VPs.
 */
#include "tlfs/program.h"

TLFS_GUEST(TL0466)
{
    apic_enable();
    if (vp == 0)
        ENABLE_HYPERCALLS();
    SYNC();
    if (vp == 1) {
        SHARED[0] = 1;
        while (!state->interrupts)
            halt();
    } else {
        WAIT(SHARED[0]);
        delay(QUIET);
        CHECK_EQ(STATUS(cluster_ipi(VECTOR_A, 3)), 0);
        EXPECT_INTERRUPTS(1);
    }
    SYNC();
    CHECK_EQ(state->vectors[0], VECTOR_A);
}

TLFS_PROGRAM_TEST(TL0466, .vps = 2, .privileges = TLFS_HV_ACCESS_HYPERCALL,
                  .hypercalls = TLFS_CALL_CLUSTER_IPI)

REGISTER_TLFS_TEST(TL0466, test,
                   "IPI to both VPs with one of them halted reaches both",
                   TLFS_SPEC_V6_0B, "10.5");
