/* SPDX-License-Identifier: Apache-2.0 */
/*
 * TLFS 6.0b section 11.5 sets the event flag in the SIEF page and raises the interrupt of the
 * SINT.
 */
#include "tlfs/program.h"

TLFS_GUEST(TL0313)
{
    apic_enable();
    wrmsr(MSR_SIEFP, PAGE(0) | ENABLE);
    wrmsr(MSR_SCONTROL, ENABLE);
    wrmsr(MSR_SINT(2), VECTOR_A);
    SHARED[SHARED_HOST] = 2;
    host_call(TLFS_HOST_SIGNAL_EVENT);
    CHECK_EQ(SHARED[SHARED_HOST_RESULT], 0);
    EXPECT_INTERRUPTS(1);
    for (unsigned i = 0; i < TLFS_STATE_PAGE; i += 8) {
        unsigned word = 2 * 256 + HOST_EVENT_FLAG / 64 * 8;
        CHECK_EQ(load(PAGE(0) + i), i == word ? UINT64_C(1) << HOST_EVENT_FLAG % 64 : 0);
    }
}

TLFS_PROGRAM_TEST(TL0313, .privileges = TLFS_ACCESS_SYNIC)

REGISTER_TLFS_TEST(TL0313, test,
                   "Event from the parent sets its SIEF flag and raises one interrupt",
                   TLFS_SPEC_V6_0B, "11.5");
