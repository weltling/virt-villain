/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 16.11 maps the guest state fields of the enlightened VMCS. */
#include "tlfs/nested.h"

TLFS_NESTED(TL1235)
{
    NESTED_CALL(1);
}

TLFS_GUEST(TL1235)
{
    SETUP_NESTED(TL1235);
    enum { SINGLE_STEP = 1 << 14 };
    /* A single step trap from before the entry. The bitmap turns the #DB into an exit. */
    vmcs->guest_pending_debug = SINGLE_STEP;
    vmcs->guest_rflags |= 0x100;
    vmcs->exception_bitmap = 1 << 1;
    EXPECT_EXIT(vmcs, EXIT_EXCEPTION);
    CHECK_EQ(vmcs->exit_interruption & 0xff, 1);
    CHECK_EQ(vmcs->exit_qualification & SINGLE_STEP, SINGLE_STEP);
}

TLFS_PROGRAM_TEST(TL1235, .nested = true, .privileges = TLFS_ACCESS_APIC)

REGISTER_TLFS_TEST(TL1235, test,
                   "Guest pending debug exception field raises #DB",
                   TLFS_SPEC_V6_0B, "16.11");
