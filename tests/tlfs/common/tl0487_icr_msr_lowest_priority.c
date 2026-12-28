/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 10.2.3 accesses the ICR high and ICR low registers of the APIC. */
#include "tlfs/program.h"

TLFS_GUEST(TL0487)
{
    enum { APIC_LDR = 0xd0, APIC_DFR = 0xe0, LOGICAL = 0x800, LOWEST_PRIORITY = 0x100 };
    apic_enable();
    apic_write(APIC_DFR, 0xffffffff);
    apic_write(APIC_LDR, 0x01000000 << vp);
    SYNC();
    if (vp == 0)
        wrmsr(MSR_ICR, UINT64_C(0x03) << 56 | 0x4000 | LOGICAL | LOWEST_PRIORITY | VECTOR_A);
    SYNC();
    irq_on();
    delay(QUIET);
    irq_off();
    SYNC();
    CHECK_EQ(TLFS_DATA->vp[0].interrupts + TLFS_DATA->vp[1].interrupts, 1);
}

TLFS_PROGRAM_TEST(TL0487, .vps = 2, .privileges = TLFS_ACCESS_APIC)

REGISTER_TLFS_TEST(TL0487, test,
                   "ICR MSR sends lowest priority to one VP only",
                   TLFS_SPEC_V6_0B, "10.2.3");
