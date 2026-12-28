/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 16.11 maps the control fields of the enlightened VMCS. */
#include "tlfs/nested.h"

TLFS_NESTED(TL1265)
{
    state->fault = 0;
    TRY("vmcall", :: "a"(UINT64_C(1)), TRY_INPUT : "r11", "memory", "cc");
    NESTED_CALL(state->fault);
    NESTED_CALL(state->fault_code);
    irq_on();
    NESTED_CALL(state->interrupts);
    NESTED_CALL(state->interrupts);
    __asm__ volatile ("vmcall; int $0x61" :: "a"(UINT64_C(5)) : "memory", "cc");
    irq_off();
    NESTED_CALL(state->interrupts);
}

TLFS_GUEST(TL1265)
{
    SETUP_NESTED(TL1265);
    apic_enable();
    EXPECT_CALL(vmcs, 1);
    vmcs->entry_interruption = EVENT(EVENT_EXCEPTION, VECTOR_GP) | EVENT_ERROR_CODE;
    vmcs->entry_error_code = 0x5678;
    EXPECT_CALL(vmcs, VECTOR_GP);
    /* The hypervisor clears the valid bit after the injection. */
    CHECK_EQ(vmcs->entry_interruption >> 31, 0);
    EXPECT_CALL(vmcs, 0x5678);
    EXPECT_CALL(vmcs, 0);
    vmcs->entry_interruption = EVENT(EVENT_INTERRUPT, VECTOR_A);
    EXPECT_CALL(vmcs, 1);
    CHECK_EQ(state->vectors[0], VECTOR_A);
    EXPECT_CALL(vmcs, 5);
    /* The instruction length moves RIP behind INT. */
    vmcs->entry_interruption = EVENT(EVENT_SOFTWARE_INTERRUPT, 0x61);
    vmcs->entry_length = 2;
    EXPECT_CALL(vmcs, 2);
    CHECK_EQ(state->vectors[1], 0x61);
}

TLFS_PROGRAM_TEST(TL1265, .nested = true, .privileges = TLFS_ACCESS_APIC)

REGISTER_TLFS_TEST(TL1265, test,
                   "Entry event fields inject interrupts and exceptions",
                   TLFS_SPEC_V6_0B, "16.11");
