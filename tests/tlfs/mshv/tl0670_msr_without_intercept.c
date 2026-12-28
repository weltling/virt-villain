/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 8.10 describes how the parent intercepts MSR accesses. */
#include "tlfs/parent.h"

enum { UNKNOWN_MSR = 0x12345 };

TLFS_GUEST(TL0670)
{
    uint64_t value;
    CHECK_GP(try_rdmsr(state, UNKNOWN_MSR, &value));
    CHECK_GP(try_wrmsr(state, UNKNOWN_MSR, 0));
}

TLFS_PROGRAM_TEST(TL0670)

REGISTER_TLFS_TEST(TL0670, test,
                   "Unknown MSR without an intercept raises #GP",
                   TLFS_SPEC_V6_0B, "8.10");
