/* SPDX-License-Identifier: Apache-2.0 */
/*
 * TLFS 6.0b section 10.5 describes an interrupt that the call sends to the APICs of the selected
 * VPs.
 */
#include "tlfs/program.h"

TLFS_GUEST(TL0470)
{
    apic_enable();
    ENABLE_HYPERCALLS();
    for (unsigned i = 0; i < 10; ++i)
        CHECK_EQ(STATUS(cluster_ipi(0x31 + 0x11 * i, 1)), 0);
    EXPECT_INTERRUPTS(10);
    /* The APIC delivers the highest vector first. */
    for (unsigned i = 0; i < 10; ++i)
        CHECK_EQ(state->vectors[i], 0x31 + 0x11 * (9 - i));
}

TLFS_PROGRAM_TEST(TL0470, .privileges = TLFS_HV_ACCESS_HYPERCALL,
                  .hypercalls = TLFS_CALL_CLUSTER_IPI)

REGISTER_TLFS_TEST(TL0470, test,
                   "Ten different vectors sent in one burst all arrive",
                   TLFS_SPEC_V6_0B, "10.5");
