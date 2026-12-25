/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 7.8 requires a VP index below the maximum number of VPs in leaf 0x40000005. */
#include "tlfs/program.h"

TLFS_GUEST(TL0320)
{
    uint32_t regs[4];
    cpuid(0x40000005, regs);
    /* Zero means that the hypervisor does not report the limit. */
    if (regs[0])
        CHECK_GT(regs[0], rdmsr(MSR_VP_INDEX));
}

TLFS_PROGRAM_TEST(TL0320, .vps = 2, .privileges = TLFS_HV_ACCESS_VP_INDEX)

REGISTER_TLFS_TEST(TL0320, test,
                   "Maximum VP count in leaf 0x40000005 is zero or above every VP index",
                   TLFS_SPEC_V6_0B, "7.8");
