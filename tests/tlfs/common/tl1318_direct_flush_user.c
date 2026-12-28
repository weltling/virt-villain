/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 16.8 describes the direct virtual flush of a nested guest. */
#include "tlfs/nested.h"

TLFS_NESTED(TL1318)
{
    NESTED_CALL(TRY_USER(state, "mov $2, %%ecx; mov $0, %%edx; call *%%rax", TLFS_HYPERCALL_PAGE));
}

TLFS_GUEST(TL1318)
{
    SETUP_NESTED(TL1318);
    uint32_t regs[4];
    cpuid(0x4000000a, regs);
    if (!(regs[0] & 1 << 17))
        UNSUPPORTED();
    enable_direct_flush(vp, vmcs);
    EXPECT_CALL(vmcs, VECTOR_UD);
}

TLFS_PROGRAM_TEST(TL1318, .nested = true, .privileges = TLFS_ACCESS_APIC | TLFS_HV_ACCESS_HYPERCALL,
                  .user = true)

REGISTER_TLFS_TEST(TL1318, test,
                   "Nested flush from user mode raises #UD",
                   TLFS_SPEC_V6_0B, "16.8");
