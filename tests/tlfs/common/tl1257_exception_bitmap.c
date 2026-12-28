/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 16.11 maps the control fields of the enlightened VMCS. */
#include "tlfs/nested.h"

TLFS_NESTED(TL1257)
{
    uint64_t value;
    CHECK_FAULT(try_load(state, UINT64_C(1) << 62, &value), VECTOR_GP);
    NESTED_CALL(1);
    __asm__ volatile ("ud2");
    NESTED_CALL(2);
    value = load(WINDOW(5) + 0x18);
    NESTED_CALL(value);
}

TLFS_GUEST(TL1257)
{
    SETUP_NESTED(TL1257);
    enum { ERROR_CODE_VALID = 1 << 11 };
    vmcs->exception_bitmap = 1 << VECTOR_UD | 1 << VECTOR_PF;
    /* #GP goes to the nested guest. */
    EXPECT_CALL(vmcs, 1);
    EXPECT_EXIT(vmcs, EXIT_EXCEPTION);
    CHECK_EQ(vmcs->exit_interruption & 0xff, VECTOR_UD);
    CHECK_EQ(vmcs->exit_interruption & ERROR_CODE_VALID, 0);
    vmcs->guest_rip += 2;
    EXPECT_CALL(vmcs, 2);
    EXPECT_EXIT(vmcs, EXIT_EXCEPTION);
    CHECK_EQ(vmcs->exit_interruption & 0xff, VECTOR_PF);
    CHECK_EQ(vmcs->exit_interruption & ERROR_CODE_VALID, ERROR_CODE_VALID);
    CHECK_EQ(vmcs->exit_error_code, 0);
    CHECK_EQ(vmcs->exit_qualification, WINDOW(5) + 0x18);
    store(PAGE(0) + 0x18, MARK(1));
    map(5, PAGE(0) | PTE_RW);
    EXPECT_CALL(vmcs, MARK(1));
}

TLFS_PROGRAM_TEST(TL1257, .nested = true, .privileges = TLFS_ACCESS_APIC)

REGISTER_TLFS_TEST(TL1257, test,
                   "Exception bitmap selects the vectors and the exit describes the exception",
                   TLFS_SPEC_V6_0B, "16.11");
