/* SPDX-License-Identifier: Apache-2.0 */
/*
 * TLFS 6.0b section 10.2.3.1 performs an EOI, which has no effect without an interrupt in
 * service.
 */
#include "tlfs/program.h"

TLFS_GUEST(TL0490)
{
    apic_enable();
    for (unsigned i = 0; i < 10; ++i)
        wrmsr(MSR_EOI, 0);
    self_ipi(VECTOR_A);
    wrmsr(MSR_EOI, 0);
    CHECK_EQ(apic_pending(VECTOR_A), 1);
    EXPECT_INTERRUPTS(1);
}

TLFS_PROGRAM_TEST(TL0490, .privileges = TLFS_ACCESS_APIC)

REGISTER_TLFS_TEST(TL0490, test,
                   "EOI MSR without an interrupt in service has no effect",
                   TLFS_SPEC_V6_0B, "10.2.3.1");
