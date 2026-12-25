/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 10.2.3 maps the high half of this MSR to the APIC ICR high register. */
#include "tlfs/program.h"

TLFS_GUEST(TL0262)
{
    enum { APIC_ID = 0x20 };
    apic_enable();
    SHARED[vp] = apic_read(APIC_ID) >> 24;
    SYNC();
    if (vp == 0) {
        wrmsr(MSR_ICR, SHARED[1] << 56 | 0x4000 | VECTOR_A);
        WAIT(TLFS_DATA->vp[1].interrupts == 1);
    } else {
        EXPECT_INTERRUPTS(1);
        CHECK_EQ(state->vectors[0], VECTOR_A);
    }
}

TLFS_PROGRAM_TEST(TL0262, .vps = 2, .privileges = TLFS_ACCESS_APIC)

REGISTER_TLFS_TEST(TL0262, test, "ICR MSR write sends a fixed IPI to the APIC ID in its high half",
                   TLFS_SPEC_V6_0B, "10.2.3");
