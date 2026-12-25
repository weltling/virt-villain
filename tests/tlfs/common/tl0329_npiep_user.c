/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 8.12 raises #GP for the four blocked instructions in user mode. */
#include "tlfs/program.h"

TLFS_GUEST(TL0329)
{
    wrmsr(MSR_NPIEP, 0);
    CHECK_FAULT(TRY_USER(state, "sgdt (%%rax)", PAGE(0)), 0);
    CHECK_FAULT(TRY_USER(state, "sidt (%%rax)", PAGE(0)), 0);
    CHECK_FAULT(TRY_USER(state, "sldt (%%rax)", PAGE(0)), 0);
    CHECK_FAULT(TRY_USER(state, "str (%%rax)", PAGE(0)), 0);
    wrmsr(MSR_NPIEP, 0xf);
    CHECK_GP(TRY_USER(state, "sgdt (%%rax)", PAGE(0)));
    CHECK_GP(TRY_USER(state, "sidt (%%rax)", PAGE(0)));
    CHECK_GP(TRY_USER(state, "sldt (%%rax)", PAGE(0)));
    CHECK_GP(TRY_USER(state, "str (%%rax)", PAGE(0)));
}

TLFS_PROGRAM_TEST(TL0329, .features = TLFS_FEATURE_NPIEP, .user = true)

REGISTER_TLFS_TEST(TL0329, test, "NPIEP blocks SGDT, SIDT, SLDT and STR in user mode with #GP",
                   TLFS_SPEC_V6_0B, "8.12");
