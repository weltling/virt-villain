/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 12.1 never signals an expiration before its scheduled time. */
#include "tlfs/program.h"

TLFS_GUEST(TL0231)
{
    SETUP_SINT1();
    uint64_t period = 20 * MS, start = rdmsr(MSR_CLOCK);
    wrmsr(MSR_TIMER_COUNT(0), period);
    wrmsr(MSR_TIMER_CONFIG(0), TIMER_SINT(1) | TIMER_PERIODIC | ENABLE);
    for (unsigned i = 1; i <= 5; ++i) {
        WAIT(message_type(SLOT(PAGE(0), 1)) == TIMER_MESSAGE);
        CHECK_GE(MESSAGE_DELIVERY(SLOT(PAGE(0), 1)), start + i * period);
        store32(SLOT(PAGE(0), 1), 0);
        wrmsr(MSR_EOM, 0);
    }
}

TLFS_PROGRAM_TEST(TL0231, .privileges = SYNIC_TIMERS)

REGISTER_TLFS_TEST(TL0231, test,
                   "Expiration n of a periodic timer is not before n periods after enable",
                   TLFS_SPEC_V6_0B, "12.1");
