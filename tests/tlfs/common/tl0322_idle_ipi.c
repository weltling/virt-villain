/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 7.5 wakes an idle VP for an interrupt even when the interrupt is masked. */
#include "tlfs/program.h"

TLFS_GUEST(TL0322)
{
    apic_enable();
    if (vp == 0)
        ENABLE_HYPERCALLS();
    SYNC();
    if (vp == 1) {
        SHARED[0] = 1;
        while (!apic_pending(VECTOR_A))
            rdmsr(MSR_GUEST_IDLE);
        CHECK_EQ(state->interrupts, 0);
        EXPECT_INTERRUPTS(1);
    } else {
        WAIT(SHARED[0]);
        delay(QUIET);
        CHECK_EQ(STATUS(cluster_ipi(VECTOR_A, 2)), 0);
    }
    SYNC();
}

TLFS_PROGRAM_TEST(TL0322, .vps = 2, .privileges = TLFS_HV_ACCESS_HYPERCALL | TLFS_ACCESS_GUEST_IDLE,
                  .hypercalls = TLFS_CALL_CLUSTER_IPI)

REGISTER_TLFS_TEST(TL0322, test, "Guest idle ends when an IPI arrives with IF clear",
                   TLFS_SPEC_V6_0B, "7.5");
