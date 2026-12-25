/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 8.12 assigns one enable bit to each instruction. */
#include "tlfs/program.h"

TLFS_GUEST(TL0330)
{
    for (unsigned bit = 0; bit < 4; ++bit) {
        wrmsr(MSR_NPIEP, 1U << bit);
        CHECK_FAULT(TRY_USER(state, "sgdt (%%rax)", PAGE(0)), bit == 0 ? VECTOR_GP : 0);
        CHECK_FAULT(TRY_USER(state, "sidt (%%rax)", PAGE(0)), bit == 1 ? VECTOR_GP : 0);
        CHECK_FAULT(TRY_USER(state, "sldt (%%rax)", PAGE(0)), bit == 2 ? VECTOR_GP : 0);
        CHECK_FAULT(TRY_USER(state, "str (%%rax)", PAGE(0)), bit == 3 ? VECTOR_GP : 0);
    }
}

TLFS_PROGRAM_TEST(TL0330, .features = TLFS_FEATURE_NPIEP, .user = true)

REGISTER_TLFS_TEST(TL0330, test, "Each NPIEP bit blocks only its own instruction",
                   TLFS_SPEC_V6_0B, "8.12");
