/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 16.11 maps the control fields of the enlightened VMCS. */
#include "tlfs/nested.h"

TLFS_NESTED(TL1259)
{
    /* The provider lets the VP continue after this port. */
    port_out(1, TLFS_STATE_YIELD_PORT, 0);
    port_out(1, 0x90, 0);
    port_in(2, 0x90, 0);
    port_out(4, 0x9000, 0);
}

TLFS_GUEST(TL1259)
{
    SETUP_NESTED(TL1259);
    store8(PAGE(26) + 0x90 / 8, 1);
    store8(PAGE(27) + 0x1000 / 8, 1);
    vmcs->processor_controls = vmx_control(state, MSR_VMX_PROC, PROC_IO_BITMAPS | PROC_MSR_BITMAPS);
    vmcs->io_bitmap_a = PAGE(26);
    vmcs->io_bitmap_b = PAGE(27);
    /* The size, the direction and the port are in the exit qualification. */
    EXPECT_EXIT(vmcs, EXIT_IO);
    CHECK_EQ(vmcs->exit_qualification & 0xffff000f, 0x900000);
    CHECK_EQ(vmcs->exit_length, 1);
    SKIP_INSTRUCTION(vmcs);
    EXPECT_EXIT(vmcs, EXIT_IO);
    CHECK_EQ(vmcs->exit_qualification & 0xffff000f, 0x900009);
    SKIP_INSTRUCTION(vmcs);
    EXPECT_EXIT(vmcs, EXIT_IO);
    CHECK_EQ(vmcs->exit_qualification & 0xffff000f, 0x90000003);
}

TLFS_PROGRAM_TEST(TL1259, .nested = true, .privileges = TLFS_ACCESS_APIC)

REGISTER_TLFS_TEST(TL1259, test,
                   "I/O bitmaps select the ports and the exit describes the access",
                   TLFS_SPEC_V6_0B, "16.11");
