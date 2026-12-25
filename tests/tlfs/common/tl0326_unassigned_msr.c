/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 8.10 raises #GP for an MSR that is neither virtualized nor intercepted. */
#include "tlfs/program.h"

TLFS_GUEST(TL0326)
{
    uint64_t value;
    for (uint32_t msr = 0x4000ff00; msr < 0x4000ff10; ++msr) {
        CHECK_GP(try_rdmsr(state, msr, &value));
        CHECK_GP(try_wrmsr(state, msr, 0));
    }
}

TLFS_PROGRAM_TEST(TL0326)

REGISTER_TLFS_TEST(TL0326, test, "Unassigned synthetic MSR raises #GP for reads and writes",
                   TLFS_SPEC_V6_0B, "8.10");
