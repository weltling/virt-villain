/* SPDX-License-Identifier: Apache-2.0 */
/*
 * TLFS 6.0b section 10.2 keeps the interrupt controller of a VP compatible with an APIC, which
 * can be disabled.
 */
#include "tlfs/program.h"

TLFS_GUEST(TL0475)
{
    apic_enable();
    if (vp == 0)
        ENABLE_HYPERCALLS();
    SYNC();
    if (vp == 1) {
        apic_write(APIC_SPURIOUS, 0xff);
        apic_enable();
    }
    SYNC();
    if (vp == 0)
        CHECK_EQ(STATUS(cluster_ipi(VECTOR_A, 2)), 0);
    else
        EXPECT_INTERRUPTS(1);
    SYNC();
}

TLFS_PROGRAM_TEST(TL0475, .vps = 2, .privileges = TLFS_HV_ACCESS_HYPERCALL,
                  .hypercalls = TLFS_CALL_CLUSTER_IPI)

REGISTER_TLFS_TEST(TL0475, test,
                   "IPI is accepted again after the APIC is enabled again",
                   TLFS_SPEC_V6_0B, "10.2");
