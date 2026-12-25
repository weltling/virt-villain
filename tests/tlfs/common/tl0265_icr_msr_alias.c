/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 10.2.3 reads and writes the APIC ICR registers. */
#include "tlfs/program.h"

TLFS_GUEST(TL0265)
{
    /* Ignore the delivery status in bit 12. */
    const uint64_t mask = ~UINT64_C(0x1000);
    apic_enable();
    wrmsr(MSR_ICR, UINT64_C(0x03) << 56 | 0x44000 | VECTOR_A);
    CHECK_EQ(apic_read(APIC_ICR_HIGH), 0x03000000);
    CHECK_EQ(apic_read(APIC_ICR_LOW) & mask, 0x44000 | VECTOR_A);
    apic_write(APIC_ICR_HIGH, 0x05000000);
    apic_write(APIC_ICR_LOW, 0x44000 | VECTOR_B);
    CHECK_EQ(rdmsr(MSR_ICR) & mask, UINT64_C(0x05) << 56 | 0x44000 | VECTOR_B);
}

TLFS_PROGRAM_TEST(TL0265, .privileges = TLFS_ACCESS_APIC)

REGISTER_TLFS_TEST(TL0265, test,
                   "ICR MSR and the APIC ICR registers show the same values in both directions",
                   TLFS_SPEC_V6_0B, "10.2.3");
