/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 12.5 uses all 64 bits of the count. */
#include "tlfs/program.h"

TLFS_GUEST(TL0445)
{
    SETUP_SINT1();
    /* The low 32 bits alone would name a time in the past. */
    wrmsr(MSR_TIMER_COUNT(0), UINT64_C(0x100000001));
    wrmsr(MSR_TIMER_CONFIG(0), TIMER_SINT(1) | ENABLE);
    EXPECT_QUIET();
    CHECK_EQ(message_type(SLOT(PAGE(0), 1)), 0);
    CHECK_EQ(rdmsr(MSR_TIMER_CONFIG(0)) & ENABLE, ENABLE);
}

TLFS_PROGRAM_TEST(TL0445, .privileges = SYNIC_TIMERS)

REGISTER_TLFS_TEST(TL0445, test,
                   "Timer count uses its upper 32 bits",
                   TLFS_SPEC_V6_0B, "12.5");
