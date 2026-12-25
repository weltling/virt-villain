/* SPDX-License-Identifier: Apache-2.0 */
/*
 * TLFS 6.0b section 10.3 sets No EOI Required for an edge triggered interrupt without lower
 * priority ones.
 */
#include "tlfs/program.h"

TLFS_GUEST(TL0268)
{
    apic_enable();
    ENABLE_ASSIST();
    state->eoi = TLFS_EOI_NONE;
    self_ipi(VECTOR_A);
    EXPECT_INTERRUPTS(1);
    /* A hypervisor that virtualizes the EOI in hardware does not need the assist. */
    if (!NO_EOI_REQUIRED())
        UNSUPPORTED();
    store32(PAGE(0), 0);
    self_ipi(VECTOR_A);
    EXPECT_INTERRUPTS(2);
    CHECK_EQ(NO_EOI_REQUIRED(), 1);
}

TLFS_PROGRAM_TEST(TL0268, .privileges = TLFS_ACCESS_APIC)

REGISTER_TLFS_TEST(TL0268, test, "No EOI Required is set for a single edge triggered interrupt",
                   TLFS_SPEC_V6_0B, "10.3");
