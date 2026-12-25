/* SPDX-License-Identifier: Apache-2.0 */
/*
 * TLFS 6.0b section 10.5 sends an edge triggered fixed interrupt, which stays pending while IF is
 * clear.
 */
#include "tlfs/program.h"

TLFS_GUEST(TL0250)
{
    ENABLE_HYPERCALLS();
    apic_enable();
    CHECK_EQ(STATUS(cluster_ipi(VECTOR_A, 1)), 0);
    WAIT(apic_pending(VECTOR_A));
    CHECK_EQ(apic_read(APIC_TMR(VECTOR_A)) & APIC_BIT(VECTOR_A), 0);
    delay(QUIET);
    CHECK_EQ(state->interrupts, 0);
    EXPECT_INTERRUPTS(1);
    EXPECT_QUIET();
}

TLFS_PROGRAM_TEST(TL0250, .privileges = TLFS_HV_ACCESS_HYPERCALL,
                  .hypercalls = TLFS_CALL_CLUSTER_IPI)

REGISTER_TLFS_TEST(TL0250, test, "IPI stays pending while IF is clear and is edge triggered",
                   TLFS_SPEC_V6_0B, "10.5");
