/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 11.5 raises an interrupt only when the event flag was clear before. */
#include "tlfs/program.h"

TLFS_GUEST(TL0314)
{
    apic_enable();
    wrmsr(MSR_SIEFP, PAGE(0) | ENABLE);
    wrmsr(MSR_SCONTROL, ENABLE);
    wrmsr(MSR_SINT(2), VECTOR_A);
    SHARED[SHARED_HOST] = 2;
    host_call(TLFS_HOST_SIGNAL_EVENT);
    CHECK_EQ(SHARED[SHARED_HOST_RESULT], 0);
    EXPECT_INTERRUPTS(1);
    host_call(TLFS_HOST_SIGNAL_EVENT);
    EXPECT_QUIET();
    store(PAGE(0) + 2 * 256 + HOST_EVENT_FLAG / 64 * 8, 0);
    host_call(TLFS_HOST_SIGNAL_EVENT);
    EXPECT_INTERRUPTS(2);
}

TLFS_PROGRAM_TEST(TL0314, .privileges = TLFS_ACCESS_SYNIC)

REGISTER_TLFS_TEST(TL0314, test, "Event for a flag that is already set raises no further interrupt",
                   TLFS_SPEC_V6_0B, "11.5");
