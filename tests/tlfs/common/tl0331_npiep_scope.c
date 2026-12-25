/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 8.12 limits only user mode code and is configured for each VP. */
#include "tlfs/program.h"

TLFS_GUEST(TL0331)
{
    if (vp == 0) {
        wrmsr(MSR_NPIEP, 0xf);
        __asm__ volatile ("sgdt (%0)" :: "r"(PAGE(0)) : "memory");
        CHECK_GP(TRY_USER(state, "sgdt (%%rax)", PAGE(0)));
    }
    SYNC();
    if (vp == 1) {
        CHECK_EQ(rdmsr(MSR_NPIEP) & 0xf, 0);
        CHECK_FAULT(TRY_USER(state, "sgdt (%%rax)", PAGE(1)), 0);
    }
    SYNC();
}

TLFS_PROGRAM_TEST(TL0331, .vps = 2, .features = TLFS_FEATURE_NPIEP, .user = true)

REGISTER_TLFS_TEST(TL0331, test, "NPIEP leaves kernel mode and the other VP unaffected",
                   TLFS_SPEC_V6_0B, "8.12");
