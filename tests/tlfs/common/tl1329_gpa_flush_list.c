/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 16.13 describes the calls that flush second level translations. */
#include "tlfs/nested.h"

TLFS_NESTED(TL1329)
{
    for (unsigned i = 0; i < 20; ++i)
        NESTED_CALL(load(PAGE(8)));
}

TLFS_GUEST(TL1329)
{
    SETUP_NESTED(TL1329);
    enum { CALL_FLUSH_GPA_SPACE = 0x00af, CALL_FLUSH_GPA_LIST = 0x00b0, GPA_FLUSH = 1 << 18 };
    uint32_t regs[4];
    cpuid(0x4000000a, regs);
    if (!(regs[0] & GPA_FLUSH))
        UNSUPPORTED();
    ENABLE_HYPERCALLS();
    /* Second level tables that map the first 2 MiB and the APIC one to one. */
    build_ept(0);
    vmcs->processor_controls = vmx_control(state, MSR_VMX_PROC, PROC_SECONDARY | PROC_MSR_BITMAPS);
    vmcs->secondary_controls = vmx_control(state, MSR_VMX_SECONDARY, SECONDARY_EPT);
    vmcs->ept_root = PAGE(0) | EPT_WRITE_BACK;
    store(INPUT(vp), vmcs->ept_root);
    store(INPUT(vp) + 8, 0);
    for (unsigned i = 0; i < 20; ++i) {
        uint64_t page = PAGE(9 + (i & 1));
        store(page, MARK(i));
        store(ept_entry(0, PAGE(8)), page | EPT_ALL);
        /* The second form starts one page earlier and covers one additional page. */
        store(INPUT(vp) + 16, i & 2 ? PAGE(7) | 1 : PAGE(8));
        CHECK_EQ(STATUS(hypercall(CALL_FLUSH_GPA_LIST | CALL_REPS(1), INPUT(vp), 0)), 0);
        EXPECT_CALL(vmcs, MARK(i));
    }
}

TLFS_PROGRAM_TEST(TL1329, .nested = true, .privileges = TLFS_ACCESS_APIC | TLFS_HV_ACCESS_HYPERCALL)

REGISTER_TLFS_TEST(TL1329, test,
                   "HvFlushGuestPhysicalAddressList covers a page and additional pages",
                   TLFS_SPEC_V6_0B, "16.13");
