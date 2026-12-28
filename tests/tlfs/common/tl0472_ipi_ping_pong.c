/* SPDX-License-Identifier: Apache-2.0 */
/*
 * TLFS 6.0b section 10.5 describes an interrupt that the call sends to the APICs of the selected
 * VPs.
 */
#include "tlfs/program.h"

TLFS_GUEST(TL0472)
{
    apic_enable();
    if (vp == 0)
        ENABLE_HYPERCALLS();
    SYNC();
    enum { ROUNDS = 2000 };
    irq_on();
    for (uint32_t i = 1; i <= ROUNDS; ++i) {
        if (vp == 0)
            CHECK_EQ(STATUS(cluster_ipi(VECTOR_A, 2)), 0);
        WAIT(state->interrupts >= i);
        if (vp == 1)
            CHECK_EQ(STATUS(cluster_ipi(VECTOR_A, 1)), 0);
    }
    irq_off();
    CHECK_EQ(state->interrupts, ROUNDS);
}

TLFS_PROGRAM_TEST(TL0472, .vps = 2, .privileges = TLFS_HV_ACCESS_HYPERCALL,
                  .hypercalls = TLFS_CALL_CLUSTER_IPI)

REGISTER_TLFS_TEST(TL0472, test,
                   "Four thousand IPIs in ping pong are all taken",
                   TLFS_SPEC_V6_0B, "10.5");
