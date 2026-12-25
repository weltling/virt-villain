/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 12.1 never signals a timer before its expiration time. */
#include "tlfs/program.h"

TLFS_GUEST(TL0283)
{
    SETUP_SINT1();
    wrmsr(MSR_TSC_PAGE, PAGE(1) | ENABLE);
    if (!reference_time(PAGE(1)))
        UNSUPPORTED();
    for (unsigned i = 1; i <= 20; ++i) {
        uint64_t deadline = timer_start(0, 1, MS);
        EXPECT_INTERRUPTS(i);
        CHECK_GE(reference_time(PAGE(1)) + 1, deadline);
        store32(SLOT(PAGE(0), 1), 0);
        wrmsr(MSR_EOM, 0);
    }
}

TLFS_PROGRAM_TEST(TL0283, .privileges = SYNIC_TIMERS | TLFS_ACCESS_TSC_PAGE)

REGISTER_TLFS_TEST(TL0283, test, "Timer interrupt is never early against the reference TSC page",
                   TLFS_SPEC_V6_0B, "12.1");
