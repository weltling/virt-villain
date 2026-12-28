/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 16.14 offers the nested MSRs only to a nested root partition. */
#include "tlfs/program.h"

TLFS_GUEST(TL0540)
{
    enum { NESTED = 0x1000 };
    uint64_t value;
    CHECK_GP(try_rdmsr(state, MSR_SCONTROL + NESTED, &value));
    CHECK_GP(try_rdmsr(state, MSR_SVERSION + NESTED, &value));
    CHECK_GP(try_rdmsr(state, MSR_SIEFP + NESTED, &value));
    CHECK_GP(try_rdmsr(state, MSR_SIMP + NESTED, &value));
    CHECK_GP(try_wrmsr(state, MSR_EOM + NESTED, 0));
    for (unsigned i = 0; i < 16; ++i)
        CHECK_GP(try_rdmsr(state, MSR_SINT(i) + NESTED, &value));
}

TLFS_PROGRAM_TEST(TL0540, .privileges = TLFS_ACCESS_SYNIC)

REGISTER_TLFS_TEST(TL0540, test,
                   "Nested SynIC MSRs raise #GP outside a nested root",
                   TLFS_SPEC_V6_0B, "16.14");
