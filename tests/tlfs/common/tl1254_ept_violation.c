/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 16.11 maps the EPT root and the fault addresses of the enlightened VMCS. */
#include "tlfs/nested.h"

TLFS_NESTED(TL1254)
{
    NESTED_CALL(load(PAGE(8)));
    store(PAGE(8), MARK(1));
    NESTED_CALL(2);
}

TLFS_GUEST(TL1254)
{
    SETUP_NESTED(TL1254);
    enum { READ = 1, WRITE = 2, LINEAR_VALID = 1 << 7 };
    /* Second level tables that map the first 2 MiB and the APIC one to one. */
    build_ept(0);
    vmcs->processor_controls = vmx_control(state, MSR_VMX_PROC, PROC_SECONDARY | PROC_MSR_BITMAPS);
    vmcs->secondary_controls = vmx_control(state, MSR_VMX_SECONDARY, SECONDARY_EPT);
    vmcs->ept_root = PAGE(0) | EPT_WRITE_BACK;
    store(PAGE(8), MARK(0));
    store(PAGE(9), MARK(9));
    /* The nested guest sees another page at the same address. */
    store(ept_entry(0, PAGE(8)), PAGE(9) | EPT_READ | EPT_EXECUTE | EPT_MEMORY_WB);
    EXPECT_CALL(vmcs, MARK(9));
    EXPECT_EXIT(vmcs, EXIT_EPT_VIOLATION);
    CHECK_EQ(vmcs->exit_gpa, PAGE(8));
    CHECK_EQ(vmcs->exit_gva, PAGE(8));
    CHECK_EQ(vmcs->exit_qualification & (READ | WRITE | LINEAR_VALID), WRITE | LINEAR_VALID);
    store(ept_entry(0, PAGE(8)), PAGE(9) | EPT_ALL);
    invept(PAGE(0) | EPT_WRITE_BACK);
    EXPECT_CALL(vmcs, 2);
    CHECK_EQ(load(PAGE(9)), MARK(1));
    CHECK_EQ(load(PAGE(8)), MARK(0));
}

TLFS_PROGRAM_TEST(TL1254, .nested = true, .privileges = TLFS_ACCESS_APIC)

REGISTER_TLFS_TEST(TL1254, test,
                   "EPT root selects the tables and a violation reports its addresses",
                   TLFS_SPEC_V6_0B, "16.11");
