/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 12.1 skips signals of a lazy timer that could not be delivered in time. */
#include "tlfs/program.h"

TLFS_HANDLER(TL0441)
{
    uint64_t slot = SLOT(PAGE(0), 1);
    ++SHARED[0];
    SHARED[1] = MESSAGE_EXPIRATION(slot);
    store32(slot, 0);
    wrmsr(MSR_EOM, 0);
}

TLFS_GUEST(TL0441)
{
    SETUP_SINT1();
    SET_HANDLER(TL0441);
    uint64_t start = rdmsr(MSR_CLOCK);
    wrmsr(MSR_TIMER_COUNT(0), 2 * MS);
    wrmsr(MSR_TIMER_CONFIG(0), TIMER_SINT(1) | TIMER_PERIODIC | TIMER_LAZY | ENABLE);
    delay(QUIET);
    irq_on();
    WAIT(SHARED[0] >= 10);
    irq_off();
    wrmsr(MSR_TIMER_CONFIG(0), 0);
    CHECK_LE(SHARED[0], (rdmsr(MSR_CLOCK) - start) / (2 * MS));
}

TLFS_PROGRAM_TEST(TL0441, .privileges = SYNIC_TIMERS)

REGISTER_TLFS_TEST(TL0441, test,
                   "Lazy periodic timer never signals more often than scheduled",
                   TLFS_SPEC_V6_0B, "12.1");
