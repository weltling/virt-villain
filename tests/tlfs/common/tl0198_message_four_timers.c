/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 11.4 queues any number of message buffers for one SINT. */
#include "tlfs/program.h"

TLFS_GUEST(TL0198)
{
    uint32_t seen = 0;
    SETUP_SINT1();
    for (unsigned i = 0; i < 4; ++i)
        timer_start(i, 1, 0);
    for (unsigned i = 0; i < 4; ++i) {
        WAIT(message_type(SLOT(PAGE(0), 1)) == TIMER_MESSAGE);
        uint32_t timer = MESSAGE_TIMER(SLOT(PAGE(0), 1));
        CHECK_LT(timer, 4);
        seen |= 1U << timer;
        store32(SLOT(PAGE(0), 1), 0);
        wrmsr(MSR_EOM, 0);
    }
    CHECK_EQ(seen, 0xf);
}

TLFS_PROGRAM_TEST(TL0198, .privileges = SYNIC_TIMERS)

REGISTER_TLFS_TEST(TL0198, test, "Four timers that share one SINT deliver all four messages",
                   TLFS_SPEC_V6_0B, "11.4");
