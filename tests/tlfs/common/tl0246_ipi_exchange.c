/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 10.5 sends a virtual fixed interrupt to the VPs in the mask. */
#include "tlfs/program.h"

TLFS_GUEST(TL0246)
{
    apic_enable();
    if (vp == 0)
        ENABLE_HYPERCALLS();
    SYNC();
    for (uint32_t i = 1; i <= 2000; ++i) {
        /* Interrupts of one vector can merge, so wait until the last one was taken. */
        WAIT(TLFS_DATA->vp[!vp].interrupts >= i - 1);
        CHECK_EQ(STATUS(cluster_ipi(VECTOR_A, 1U << !vp)), 0);
        irq_on();
        WAIT(state->interrupts >= i);
        irq_off();
    }
    SYNC();
}

TLFS_PROGRAM_TEST(TL0246, .vps = 2, .privileges = TLFS_HV_ACCESS_HYPERCALL,
                  .hypercalls = TLFS_CALL_CLUSTER_IPI)

REGISTER_TLFS_TEST(TL0246, test, "Both VPs exchange IPIs in a loop and none is lost",
                   TLFS_SPEC_V6_0B, "10.5");
