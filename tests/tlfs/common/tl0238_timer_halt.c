/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 12.1 signals an expiration to a halted VP. */
#include "tlfs/program.h"

TLFS_GUEST(TL0238)
{
    SETUP_SINT1();
    uint64_t deadline = timer_start(0, 1, 50 * MS);
    while (!state->interrupts)
        halt();
    CHECK_GE(rdmsr(MSR_CLOCK), deadline);
    CHECK_EQ(state->interrupts, 1);
}

TLFS_PROGRAM_TEST(TL0238, .privileges = SYNIC_TIMERS)

REGISTER_TLFS_TEST(TL0238, test, "Timer interrupt wakes a halted VP",
                   TLFS_SPEC_V6_0B, "12.1");
