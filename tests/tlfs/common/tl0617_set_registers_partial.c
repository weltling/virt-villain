/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 3.2 completes the elements before the first one that fails. */
#include "tlfs/program.h"

TLFS_GUEST(TL0617)
{
    ENABLE_HYPERCALLS();
    register_input(vp);
    wrmsr(MSR_LSTAR, 0);
    for (unsigned i = 0; i < 3; ++i) {
        store(INPUT(vp) + 16 + 32 * i, i == 1 ? REG_INVALID : REG_LSTAR);
        store(INPUT(vp) + 24 + 32 * i, 0);
        store(INPUT(vp) + 32 + 32 * i, 0x1000 * (i + 1));
        store(INPUT(vp) + 40 + 32 * i, 0);
    }
    uint64_t result = hypercall(CALL_SET_REGISTERS | CALL_REPS(3), INPUT(vp), 0);
    CHECK_NE(STATUS(result), 0);
    CHECK_EQ(REPS(result), 1);
    CHECK_EQ(rdmsr(MSR_LSTAR), 0x1000);
}

TLFS_PROGRAM_TEST(TL0617, .privileges = TLFS_HV_ACCESS_HYPERCALL,
                  .call_privileges = TLFS_ACCESS_VP_REGISTERS)

REGISTER_TLFS_TEST(TL0617, test,
                   "Child list with one invalid value reports the reps before it",
                   TLFS_SPEC_V6_0B, "3.2");
