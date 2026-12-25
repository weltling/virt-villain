/* SPDX-License-Identifier: Apache-2.0 */
/*
 * TLFS 6.0b section 11.4 acknowledges the interrupt only when the priority of the VP is below its
 * vector.
 */
#include "tlfs/program.h"

TLFS_GUEST(TL0215)
{
    SETUP_SINT1();
    apic_write(APIC_TPR, VECTOR_A & 0xf0);
    timer_start(0, 1, 0);
    WAIT(message_type(SLOT(PAGE(0), 1)) == TIMER_MESSAGE);
    EXPECT_QUIET();
    apic_write(APIC_TPR, 0);
    EXPECT_INTERRUPTS(1);
}

TLFS_PROGRAM_TEST(TL0215, .privileges = SYNIC_TIMERS)

REGISTER_TLFS_TEST(TL0215, test,
                   "SINT interrupt waits until the TPR drops below its priority class",
                   TLFS_SPEC_V6_0B, "11.4");
