/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 7.8.7 defines the VP assist page and its EOI assist field. */
#include "tlfs/program.h"

TLFS_GUEST(TL0508)
{
    apic_enable();
    ENABLE_ASSIST();
    state->eoi = TLFS_EOI_ASSIST;
    self_ipi(VECTOR_A);
    EXPECT_INTERRUPTS(1);
    wrmsr(MSR_ASSIST, 0);
    for (unsigned i = 2; i <= 10; ++i) {
        state->eoi = i & 1 ? TLFS_EOI_APIC : TLFS_EOI_MSR;
        self_ipi(VECTOR_A);
        EXPECT_INTERRUPTS(i);
        CHECK_EQ(apic_in_service(VECTOR_A), 0);
    }
}

TLFS_PROGRAM_TEST(TL0508, .privileges = TLFS_ACCESS_APIC)

REGISTER_TLFS_TEST(TL0508, test,
                   "VP assist page disabled keeps conventional EOI working",
                   TLFS_SPEC_V6_0B, "7.8.7");
