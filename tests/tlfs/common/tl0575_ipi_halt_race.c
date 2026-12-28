/* SPDX-License-Identifier: Apache-2.0 */
/*
 * TLFS 6.0b section 10.5 describes an interrupt that the call sends to the APICs of the selected
 * VPs.
 */
#include "tlfs/program.h"

TLFS_GUEST(TL0575)
{
    enum { ROUNDS = 3000 };
    apic_enable();
    if (vp == 0)
        ENABLE_HYPERCALLS();
    SYNC();
    for (uint32_t i = 1; i <= ROUNDS; ++i) {
        if (vp == 0) {
            WAIT(SHARED[0] == i);
            /* The interrupt arrives before, during and after the entry to HLT. */
            delay(i % 100 * 50);
            CHECK_EQ(STATUS(cluster_ipi(VECTOR_A, 2)), 0);
        } else {
            SHARED[0] = i;
            while (state->interrupts < i)
                halt();
            CHECK_EQ(state->interrupts, i);
        }
    }
    SYNC();
}

TLFS_PROGRAM_TEST(TL0575, .vps = 2, .privileges = TLFS_HV_ACCESS_HYPERCALL,
                  .hypercalls = TLFS_CALL_CLUSTER_IPI)

REGISTER_TLFS_TEST(TL0575, test,
                   "IPIs during HLT entry are never lost",
                   TLFS_SPEC_V6_0B, "10.5");
