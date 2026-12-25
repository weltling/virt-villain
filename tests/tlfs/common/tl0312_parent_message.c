/* SPDX-License-Identifier: Apache-2.0 */
/*
 * TLFS 6.0b section 11.10 delivers a message with its type, origination ID and payload into the
 * slot of its SINT.
 */
#include "tlfs/program.h"

TLFS_GUEST(TL0312)
{
    apic_enable();
    wrmsr(MSR_SIMP, PAGE(0) | ENABLE);
    wrmsr(MSR_SCONTROL, ENABLE);
    wrmsr(MSR_SINT(2), VECTOR_A);
    SHARED[SHARED_HOST] = 2;
    host_call(TLFS_HOST_POST_MESSAGE);
    CHECK_EQ(SHARED[SHARED_HOST_RESULT], 0);
    WAIT(message_type(SLOT(PAGE(0), 2)));
    CHECK_EQ(message_type(SLOT(PAGE(0), 2)), HOST_MESSAGE_TYPE);
    CHECK_EQ(load(SLOT(PAGE(0), 2) + 8), HOST_MESSAGE_PORT);
    for (uint32_t i = 16; i < 256; i += 4)
        CHECK_EQ(load32(SLOT(PAGE(0), 2) + i), i * 0x01010101 + 0x03020100);
    EXPECT_INTERRUPTS(1);
}

TLFS_PROGRAM_TEST(TL0312, .privileges = TLFS_ACCESS_SYNIC)

REGISTER_TLFS_TEST(TL0312, test,
                   "Message from the parent arrives in the slot of its SINT with the port ID",
                   TLFS_SPEC_V6_0B, "11.10");
