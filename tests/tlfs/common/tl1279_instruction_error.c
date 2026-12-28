/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 16.11 maps the exit information fields of the enlightened VMCS. */
#include "tlfs/nested.h"

TLFS_NESTED(TL1279)
{
    NESTED_CALL(1);
}

TLFS_GUEST(TL1279)
{
    SETUP_NESTED(TL1279);
    enum { ERROR_CONTROLS = 7, ERROR_HOST_STATE = 8 };
    uint32_t pin = vmcs->pin_controls;
    /* Virtual NMIs require NMI exits. */
    vmcs->pin_controls = pin | 1 << 5;
    /* ZF announces a valid error number, CF does not. */
    CHECK_EQ(try_enter(state, vmcs) & 0x41, 0x40);
    CHECK_EQ(vmcs->instruction_error, ERROR_CONTROLS);
    vmcs->pin_controls = pin;
    vmcs->host_cr4 |= UINT64_C(1) << 40;
    CHECK_EQ(try_enter(state, vmcs) & 0x41, 0x40);
    CHECK_EQ(vmcs->instruction_error, ERROR_HOST_STATE);
    vmcs->host_cr4 = read_cr4();
    EXPECT_CALL(vmcs, 1);
}

TLFS_PROGRAM_TEST(TL1279, .nested = true, .privileges = TLFS_ACCESS_APIC)

REGISTER_TLFS_TEST(TL1279, test,
                   "Instruction error field reports a failed entry",
                   TLFS_SPEC_V6_0B, "16.11");
