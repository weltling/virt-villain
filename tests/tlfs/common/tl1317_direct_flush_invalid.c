/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 16.8 describes the direct virtual flush of a nested guest. */
#include "tlfs/nested.h"

TLFS_NESTED(TL1317)
{
    NESTED_CALL(STATUS(flush_space(vp, read_cr3(), 1 << 20, 1)));
}

TLFS_GUEST(TL1317)
{
    SETUP_NESTED(TL1317);
    uint32_t regs[4];
    cpuid(0x4000000a, regs);
    if (!(regs[0] & 1 << 17))
        UNSUPPORTED();
    enable_direct_flush(vp, vmcs);
    EXPECT_CALL(vmcs, INVALID_PARAMETER);
}

TLFS_PROGRAM_TEST(TL1317, .nested = true, .privileges = TLFS_ACCESS_APIC | TLFS_HV_ACCESS_HYPERCALL)

REGISTER_TLFS_TEST(TL1317, test,
                   "Nested flush with reserved flags returns INVALID_PARAMETER",
                   TLFS_SPEC_V6_0B, "16.8");
