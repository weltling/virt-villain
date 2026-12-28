/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 2.3 reports the largest hypervisor leaf. */
#include "tlfs/program.h"

TLFS_GUEST(TL0554)
{
    uint32_t first[4], regs[4];
    cpuid(0x40000000, first);
    /* Leaves beyond the maximum must not look like another hypervisor interface. */
    for (uint32_t leaf = first[0] + 1; leaf < first[0] + 64; ++leaf) {
        cpuid(leaf, regs);
        CHECK_NE(regs[0], TLFS_HV_INTERFACE);
        CHECK_NE(regs[1], first[1]);
    }
}

TLFS_PROGRAM_TEST(TL0554)

REGISTER_TLFS_TEST(TL0554, test,
                   "CPUID leaf beyond the maximum repeats no signature",
                   TLFS_SPEC_V6_0B, "2.3");
