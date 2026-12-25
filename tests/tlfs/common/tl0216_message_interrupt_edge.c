/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 11.4 generates an edge triggered interrupt for a message. */
#include "tlfs/program.h"

TLFS_GUEST(TL0216)
{
    SETUP_SINT1();
    state->eoi = TLFS_EOI_NONE;
    timer_start(0, 1, 0);
    WAIT(apic_pending(VECTOR_A));
    CHECK_EQ(apic_read(APIC_TMR(VECTOR_A)) & APIC_BIT(VECTOR_A), 0);
    EXPECT_INTERRUPTS(1);
    CHECK_EQ(apic_in_service(VECTOR_A), 1);
    apic_write(APIC_EOI, 0);
    CHECK_EQ(apic_in_service(VECTOR_A), 0);
}

TLFS_PROGRAM_TEST(TL0216, .privileges = SYNIC_TIMERS)

REGISTER_TLFS_TEST(TL0216, test, "SINT interrupt is edge triggered and stays in service until EOI",
                   TLFS_SPEC_V6_0B, "11.4");
