/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 16.8 describes the direct virtual flush of a nested guest. */
#include "tlfs/nested.h"

TLFS_NESTED(TL1314)
{
    enum { CALL_UNASSIGNED = 0x0005 };
    for (unsigned i = 0; i < 2; ++i)
        flush_space(vp, read_cr3(), 0, 1);
    hypercall(CALL_UNASSIGNED, 0, 0);
}

TLFS_GUEST(TL1314)
{
    SETUP_NESTED(TL1314);
    uint32_t regs[4];
    cpuid(0x4000000a, regs);
    if (!(regs[0] & 1 << 17))
        UNSUPPORTED();
    enable_direct_flush(vp, vmcs);
    /* Each of the two switches sends the flush to the nested hypervisor. */
    vmcs->enlightenments = 0;
    EXPECT_EXIT(vmcs, EXIT_VMCALL);
    CHECK_EQ(state->nested[NESTED_RCX], CALL_FLUSH_SPACE);
    SKIP_INSTRUCTION(vmcs);
    vmcs->enlightenments = VMCS_DIRECT_FLUSH;
    store32(NESTED_ASSIST(vp) + 32, 0);
    EXPECT_EXIT(vmcs, EXIT_VMCALL);
    CHECK_EQ(state->nested[NESTED_RCX], CALL_FLUSH_SPACE);
    SKIP_INSTRUCTION(vmcs);
    /* Other calls always leave the nested guest. */
    store32(NESTED_ASSIST(vp) + 32, 1);
    EXPECT_EXIT(vmcs, EXIT_VMCALL);
    CHECK_EQ(state->nested[NESTED_RCX], 5);
}

TLFS_PROGRAM_TEST(TL1314, .nested = true, .privileges = TLFS_ACCESS_APIC | TLFS_HV_ACCESS_HYPERCALL)

REGISTER_TLFS_TEST(TL1314, test,
                   "Disabled direct flush and other calls exit to the nested hypervisor",
                   TLFS_SPEC_V6_0B, "16.8");
