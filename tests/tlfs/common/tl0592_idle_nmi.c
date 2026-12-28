/* SPDX-License-Identifier: Apache-2.0 */
/*
 * TLFS 6.0b section 7.5 returns from the read when an interrupt or another event ends the idle
 * state.
 */
#include "tlfs/program.h"

TLFS_GUEST(TL0592)
{
    enum { NMI = 0x400 };
    apic_enable();
    share_apic_id(vp);
    SYNC();
    if (vp == 1) {
        SHARED[0] = 1;
        while (!state->nmis)
            rdmsr(MSR_GUEST_IDLE);
    } else {
        WAIT(SHARED[0]);
        delay(QUIET);
        send_ipi(1, NMI);
    }
    SYNC();
}

TLFS_PROGRAM_TEST(TL0592, .vps = 2, .privileges = TLFS_ACCESS_GUEST_IDLE)

REGISTER_TLFS_TEST(TL0592, test,
                   "Guest idle ends for an NMI",
                   TLFS_SPEC_V6_0B, "7.5");
