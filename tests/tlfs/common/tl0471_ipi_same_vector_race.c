/* SPDX-License-Identifier: Apache-2.0 */
/*
 * TLFS 6.0b section 10.5 describes an interrupt that the call sends to the APICs of the selected
 * VPs.
 */
#include "tlfs/program.h"

TLFS_GUEST(TL0471)
{
    apic_enable();
    if (vp == 0)
        ENABLE_HYPERCALLS();
    SYNC();
    for (unsigned i = 0; i < 500; ++i) {
        uint32_t before = TLFS_DATA->vp[1].interrupts;
        SYNC();
        CHECK_EQ(STATUS(cluster_ipi(VECTOR_A, 2)), 0);
        SYNC();
        if (vp == 1) {
            irq_on();
            WAIT(state->interrupts > before);
            irq_off();
            CHECK_EQ(apic_pending(VECTOR_A), 0);
            /* Both requests can merge. */
            CHECK_LE(state->interrupts, before + 2);
        }
        SYNC();
    }
}

TLFS_PROGRAM_TEST(TL0471, .vps = 2, .privileges = TLFS_HV_ACCESS_HYPERCALL,
                  .hypercalls = TLFS_CALL_CLUSTER_IPI)

REGISTER_TLFS_TEST(TL0471, test,
                   "Same vector sent by both VPs at once is taken at least once",
                   TLFS_SPEC_V6_0B, "10.5");
