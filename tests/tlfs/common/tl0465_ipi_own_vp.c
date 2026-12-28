/* SPDX-License-Identifier: Apache-2.0 */
/*
 * TLFS 6.0b section 10.5 describes an interrupt that the call sends to the APICs of the selected
 * VPs.
 */
#include "tlfs/program.h"

TLFS_GUEST(TL0465)
{
    apic_enable();
    ENABLE_HYPERCALLS();
    for (unsigned i = 1; i <= 100; ++i) {
        irq_on();
        uint64_t result = cluster_ipi(VECTOR_A, 1);
        WAIT(state->interrupts == i);
        irq_off();
        CHECK_EQ(STATUS(result), 0);
    }
}

TLFS_PROGRAM_TEST(TL0465, .privileges = TLFS_HV_ACCESS_HYPERCALL,
                  .hypercalls = TLFS_CALL_CLUSTER_IPI)

REGISTER_TLFS_TEST(TL0465, test,
                   "IPI to the own VP is delivered after the call returns",
                   TLFS_SPEC_V6_0B, "10.5");
