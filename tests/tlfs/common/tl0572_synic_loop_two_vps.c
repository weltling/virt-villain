/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 11.8 gives each VP its own set of SynIC registers. */
#include "tlfs/program.h"

TLFS_GUEST(TL0572)
{
    for (uint64_t i = 0; i < 500; ++i) {
        uint64_t sint = SINT_MASKED | (0x20 + (i + 7 * vp) % 200), page = PAGE(2 * vp + (i & 1));
        for (unsigned j = 0; j < 16; ++j)
            wrmsr(MSR_SINT(j), sint + j);
        wrmsr(MSR_SIMP, page | ENABLE);
        wrmsr(MSR_SCONTROL, (i + vp) & 1);
        for (unsigned j = 0; j < 16; ++j)
            CHECK_EQ(rdmsr(MSR_SINT(j)), sint + j);
        CHECK_EQ(rdmsr(MSR_SIMP) & ~UINT64_C(0xffe), page | ENABLE);
        CHECK_EQ(rdmsr(MSR_SCONTROL) & ENABLE, (i + vp) & 1);
    }
}

TLFS_PROGRAM_TEST(TL0572, .vps = 2, .privileges = TLFS_ACCESS_SYNIC)

REGISTER_TLFS_TEST(TL0572, test,
                   "Both VPs program their SynIC in a loop without cross effects",
                   TLFS_SPEC_V6_0B, "11.8");
