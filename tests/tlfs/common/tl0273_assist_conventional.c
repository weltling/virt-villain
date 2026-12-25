/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 10.3 allows conventional EOIs regardless of No EOI Required. */
#include "tlfs/program.h"

TLFS_GUEST(TL0273)
{
    apic_enable();
    ENABLE_ASSIST();
    for (unsigned i = 1; i <= 10; ++i) {
        state->eoi = i & 1 ? TLFS_EOI_APIC : TLFS_EOI_MSR;
        self_ipi(VECTOR_A);
        EXPECT_INTERRUPTS(i);
        CHECK_EQ(apic_in_service(VECTOR_A), 0);
    }
}

TLFS_PROGRAM_TEST(TL0273, .privileges = TLFS_ACCESS_APIC)

REGISTER_TLFS_TEST(TL0273, test, "Conventional EOI works while the EOI assist is enabled",
                   TLFS_SPEC_V6_0B, "10.3");
