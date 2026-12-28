/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 11.4 keeps a message that arrives while the guest writes EOM. */
#include "tlfs/program.h"

TLFS_GUEST(TL0432)
{
    enum { MESSAGES = 1000 };
    SETUP_SINT1();
    for (unsigned i = 0; i < MESSAGES; ++i) {
        /* The deadline varies around the time of the EOM write. */
        timer_start(0, 1, i % 50);
        wrmsr(MSR_EOM, 0);
        WAIT(message_type(SLOT(PAGE(0), 1)) == TIMER_MESSAGE);
        store32(SLOT(PAGE(0), 1), 0);
    }
}

TLFS_PROGRAM_TEST(TL0432, .privileges = SYNIC_TIMERS)

REGISTER_TLFS_TEST(TL0432, test,
                   "EOM race with an expiring timer loses no message",
                   TLFS_SPEC_V6_0B, "11.4");
