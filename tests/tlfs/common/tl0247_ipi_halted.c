/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 10.5 sends a virtual fixed interrupt, which wakes a halted VP. */
#include "tlfs/program.h"

TLFS_GUEST(TL0247)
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
        CHECK_EQ(STATUS(cluster_ipi(VECTOR_A, 2)), 0);
        WAIT(TLFS_DATA->vp[1].interrupts == 1);
    }
}

TLFS_PROGRAM_TEST(TL0247, .vps = 2, .privileges = TLFS_HV_ACCESS_HYPERCALL,
                  .hypercalls = TLFS_CALL_CLUSTER_IPI)

REGISTER_TLFS_TEST(TL0247, test, "IPI wakes a halted VP",
                   TLFS_SPEC_V6_0B, "10.5");
