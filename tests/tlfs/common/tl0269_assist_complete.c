/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 10.3 lets the guest complete an interrupt by clearing No EOI Required. */
#include "tlfs/program.h"

TLFS_GUEST(TL0269)
{
    apic_enable();
    ENABLE_ASSIST();
    state->eoi = TLFS_EOI_ASSIST;
    for (unsigned i = 1; i <= 10; ++i) {
        self_ipi(VECTOR_A);
        EXPECT_INTERRUPTS(i);
    }
    /* The handler writes the EOI MSR only when the bit was clear. */
    CHECK_EQ(apic_in_service(VECTOR_A), 0);
}

TLFS_PROGRAM_TEST(TL0269, .privileges = TLFS_ACCESS_APIC)

REGISTER_TLFS_TEST(TL0269, test,
                   "Clearing No EOI Required completes the interrupt and the next one arrives",
                   TLFS_SPEC_V6_0B, "10.3");
