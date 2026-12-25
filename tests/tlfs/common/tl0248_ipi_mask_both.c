/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 10.5 sends the interrupt to every VP in the mask. */
#include "tlfs/program.h"

TLFS_GUEST(TL0248)
{
    apic_enable();
    if (vp == 0)
        ENABLE_HYPERCALLS();
    SYNC();
    if (vp == 0)
        CHECK_EQ(STATUS(cluster_ipi(VECTOR_A, 3)), 0);
    EXPECT_INTERRUPTS(1);
    CHECK_EQ(state->vectors[0], VECTOR_A);
}

TLFS_PROGRAM_TEST(TL0248, .vps = 2, .privileges = TLFS_HV_ACCESS_HYPERCALL,
                  .hypercalls = TLFS_CALL_CLUSTER_IPI)

REGISTER_TLFS_TEST(TL0248, test, "Mask with both VPs interrupts both VPs",
                   TLFS_SPEC_V6_0B, "10.5");
