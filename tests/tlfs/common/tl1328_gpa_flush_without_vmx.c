/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 16.13 describes the calls that flush second level translations. */
#include "tlfs/nested.h"

TLFS_GUEST(TL1328)
{
    enum { CALL_FLUSH_GPA_SPACE = 0x00af, CALL_FLUSH_GPA_LIST = 0x00b0, GPA_FLUSH = 1 << 18 };
    uint32_t regs[4];
    cpuid(0x4000000a, regs);
    if (!(regs[0] & GPA_FLUSH))
        UNSUPPORTED();
    ENABLE_HYPERCALLS();
    store(INPUT(vp), PAGE(0) | 0x1e);
    store(INPUT(vp) + 8, 0);
    CHECK_EQ(STATUS(hypercall(CALL_FLUSH_GPA_SPACE, INPUT(vp), 0)), INVALID_VP_STATE);
}

TLFS_PROGRAM_TEST(TL1328, .nested = true, .privileges = TLFS_ACCESS_APIC | TLFS_HV_ACCESS_HYPERCALL)

REGISTER_TLFS_TEST(TL1328, test,
                   "HvFlushGuestPhysicalAddressSpace fails without a nested hypervisor",
                   TLFS_SPEC_V6_0B, "16.13");
