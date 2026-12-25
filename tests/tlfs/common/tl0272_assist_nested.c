/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 10.3 avoids the EOI only for the highest priority interrupt of a nest. */
#include "tlfs/program.h"

TLFS_GUEST(TL0272)
{
    apic_enable();
    ENABLE_ASSIST();
    state->eoi = TLFS_EOI_NONE;
    /* VECTOR_A stays in service while VECTOR_B arrives on top of it. */
    self_ipi(VECTOR_A);
    EXPECT_INTERRUPTS(1);
    self_ipi(VECTOR_B);
    EXPECT_INTERRUPTS(2);
    for (unsigned i = 0; i < 2; ++i) {
        uint32_t required = !NO_EOI_REQUIRED();
        store32(PAGE(0), 0);
        if (i)
            CHECK_EQ(required, 1);
        if (required)
            wrmsr(MSR_EOI, 0);
    }
    self_ipi(VECTOR_A);
    EXPECT_INTERRUPTS(3);
}

TLFS_PROGRAM_TEST(TL0272, .privileges = TLFS_ACCESS_APIC)

REGISTER_TLFS_TEST(TL0272, test,
                   "Nested interrupts avoid the EOI only for the highest priority one",
                   TLFS_SPEC_V6_0B, "10.3");
