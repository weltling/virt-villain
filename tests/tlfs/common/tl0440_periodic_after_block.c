/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 12.1 continues a periodic timer after a time in which signals were deferred. */
#include "tlfs/program.h"

TLFS_HANDLER(TL0440)
{
    uint64_t slot = SLOT(PAGE(0), 1);
    ++SHARED[0];
    SHARED[1] = MESSAGE_EXPIRATION(slot);
    store32(slot, 0);
    wrmsr(MSR_EOM, 0);
}

TLFS_GUEST(TL0440)
{
    SETUP_SINT1();
    SET_HANDLER(TL0440);
    wrmsr(MSR_TIMER_COUNT(0), 2 * MS);
    wrmsr(MSR_TIMER_CONFIG(0), TIMER_SINT(1) | TIMER_PERIODIC | ENABLE);
    delay(QUIET);
    CHECK_EQ(state->interrupts, 0);
    irq_on();
    WAIT(SHARED[0] >= 10);
    irq_off();
    wrmsr(MSR_TIMER_CONFIG(0), 0);
}

TLFS_PROGRAM_TEST(TL0440, .privileges = SYNIC_TIMERS)

REGISTER_TLFS_TEST(TL0440, test,
                   "Periodic timer continues after interrupts were disabled",
                   TLFS_SPEC_V6_0B, "12.1");
