/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 16.14 offers the nested MSRs only to a nested root partition. */
#include "tlfs/program.h"

TLFS_GUEST(TL0541)
{
    enum { NESTED = 0x1000 };
    uint64_t value;
    CHECK_GP(try_rdmsr(state, MSR_VP_INDEX + NESTED, &value));
    CHECK_GP(try_wrmsr(state, MSR_VP_INDEX + NESTED, 0));
}

TLFS_PROGRAM_TEST(TL0541, .privileges = TLFS_HV_ACCESS_VP_INDEX)

REGISTER_TLFS_TEST(TL0541, test,
                   "Nested VP index MSR raises #GP outside a nested root",
                   TLFS_SPEC_V6_0B, "16.14");
