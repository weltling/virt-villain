/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 16.5 lets the hypervisor cache the fields whose clean bit is set. */
#include "tlfs/nested.h"

TLFS_NESTED(TL1281)
{
    for (unsigned i = 0; i < 2; ++i)
        port_out(1, TLFS_STATE_YIELD_PORT, 0);
    NESTED_CALL(1);
}

TLFS_GUEST(TL1281)
{
    SETUP_NESTED(TL1281);
    store8(PAGE(27) + TLFS_STATE_YIELD_PORT / 8, 1 << TLFS_STATE_YIELD_PORT % 8);
    vmcs->processor_controls = vmx_control(state, MSR_VMX_PROC, PROC_IO_BITMAPS | PROC_MSR_BITMAPS);
    vmcs->io_bitmap_a = PAGE(27);
    vmcs->io_bitmap_b = PAGE(26);
    EXPECT_EXIT(vmcs, EXIT_IO);
    SKIP_INSTRUCTION(vmcs);
    /* The bit of the changed group must be clear, all others can stay set. */
    state->clean = CLEAN_ALL & ~CLEAN_IO_BITMAP;
    vmcs->io_bitmap_a = PAGE(26);
    EXPECT_CALL(vmcs, 1);
}

TLFS_PROGRAM_TEST(TL1281, .nested = true, .privileges = TLFS_ACCESS_APIC)

REGISTER_TLFS_TEST(TL1281, test,
                   "Cleared IO_BITMAP bit reloads the group",
                   TLFS_SPEC_V6_0B, "16.5");
