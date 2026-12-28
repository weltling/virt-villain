/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 8.8 places overlay pages above the mapping of the GPA. */
#include "tlfs/parent.h"

TLFS_GUEST(TL0733)
{
    enum { CALL_UNASSIGNED = 0x0005 };
    /* A message would end the test. */
    wrmsr(MSR_GUEST_OS_ID, OS_ID);
    wrmsr(MSR_HYPERCALL, NO_RAM(0) | ENABLE);
    CHECK_EQ(STATUS(hypercall_at(NO_RAM(0), CALL_UNASSIGNED, 0, 0)), INVALID_CODE);
    synic_enable(NO_RAM(1));
    wrmsr(MSR_SINT(1), VECTOR_A);
    timer_start(0, 1, 0);
    EXPECT_INTERRUPTS(1);
    CHECK_EQ(message_type(SLOT(NO_RAM(1), 1)), TIMER_MESSAGE);
}

TLFS_PROGRAM_TEST(TL0733,
                  .privileges = TLFS_HV_ACCESS_HYPERCALL | TLFS_ACCESS_SYNIC | TLFS_ACCESS_TIMER |
                                TLFS_ACCESS_CLOCK)

REGISTER_TLFS_TEST(TL0733, test,
                   "Overlay page over an unmapped GPA causes no intercept",
                   TLFS_SPEC_V6_0B, "8.8");
