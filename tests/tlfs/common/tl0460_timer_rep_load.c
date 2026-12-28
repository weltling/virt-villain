/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 3.3 lets interrupts in during a long hypercall. */
#include "tlfs/program.h"

TLFS_HANDLER(TL0460)
{
    uint64_t slot = SLOT(PAGE(0), 1);
    ++SHARED[0];
    SHARED[1] = MESSAGE_EXPIRATION(slot);
    store32(slot, 0);
    wrmsr(MSR_EOM, 0);
}

TLFS_GUEST(TL0460)
{
    enum { LAST = (TLFS_STATE_PAGE - 24) / 8 - 1 };
    ENABLE_HYPERCALLS();
    SETUP_SINT1();
    SET_HANDLER(TL0460);
    for (unsigned i = 0; i <= LAST; ++i)
        flush_entry(vp, i, WINDOW(i));
    wrmsr(MSR_TIMER_COUNT(0), MS);
    wrmsr(MSR_TIMER_CONFIG(0), TIMER_SINT(1) | TIMER_PERIODIC | ENABLE);
    irq_on();
    for (uint64_t start = rdtsc(); SHARED[0] < 50 && rdtsc() - start < TIMEOUT;) {
        uint64_t result = flush_list(vp, read_cr3(), 0, 1, LAST + 1);
        CHECK_EQ(STATUS(result), 0);
        CHECK_EQ(REPS(result), LAST + 1);
    }
    irq_off();
    wrmsr(MSR_TIMER_CONFIG(0), 0);
    CHECK_GE(SHARED[0], 50);
}

TLFS_PROGRAM_TEST(TL0460, .privileges = SYNIC_TIMERS | TLFS_HV_ACCESS_HYPERCALL,
                  .hypercalls = TLFS_CALL_FLUSH)

REGISTER_TLFS_TEST(TL0460, test,
                   "Timer interrupts arrive during long rep hypercalls",
                   TLFS_SPEC_V6_0B, "3.3");
