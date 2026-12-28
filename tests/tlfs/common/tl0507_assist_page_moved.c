/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 7.8.7 defines the VP assist page and its EOI assist field. */
#include "tlfs/program.h"

TLFS_GUEST(TL0507)
{
    apic_enable();
    ENABLE_ASSIST();
    state->eoi = TLFS_EOI_ASSIST;
    for (unsigned i = 1; i <= 20; ++i) {
        self_ipi(VECTOR_A);
        EXPECT_INTERRUPTS(i);
        wrmsr(MSR_ASSIST, PAGE(i & 1) | ENABLE);
        SHARED[ASSIST_PAGE(0)] = PAGE(i & 1);
    }
    self_ipi(VECTOR_B);
    EXPECT_INTERRUPTS(21);
}

TLFS_PROGRAM_TEST(TL0507, .privileges = TLFS_ACCESS_APIC)

REGISTER_TLFS_TEST(TL0507, test,
                   "VP assist page moved keeps EOI assist working",
                   TLFS_SPEC_V6_0B, "7.8.7");
