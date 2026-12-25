/* SPDX-License-Identifier: Apache-2.0 */
/*
 * TLFS 6.0b section 10.2.3 maps the low half of this MSR to the APIC ICR low register with its
 * delivery mode.
 */
#include "tlfs/program.h"

TLFS_GUEST(TL0263)
{
    enum { APIC_ID = 0x20 };
    apic_enable();
    SHARED[vp] = apic_read(APIC_ID) >> 24;
    SYNC();
    if (vp == 0)
        wrmsr(MSR_ICR, SHARED[1] << 56 | 0x4400);
    else
        WAIT(state->nmis == 1);
    SYNC();
    CHECK_EQ(state->nmis, vp);
}

TLFS_PROGRAM_TEST(TL0263, .vps = 2, .privileges = TLFS_ACCESS_APIC)

REGISTER_TLFS_TEST(TL0263, test, "ICR MSR write delivers an NMI to VP1",
                   TLFS_SPEC_V6_0B, "10.2.3");
