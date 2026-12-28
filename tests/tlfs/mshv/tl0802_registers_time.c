/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 12.4 lets the parent read and write the registers of a virtual processor. */
#include "tlfs/parent.h"

static test_result_t call(struct tlfs_parent *parent, unsigned vp, unsigned code)
{
    (void)code;
    volatile uint64_t *shared = parent->data->shared;
    uint64_t clock, runtime;
    PARENT_TRY(parent_get(parent, vp, REG_CLOCK, &clock));
    PARENT_TRY(parent_get(parent, vp, REG_VP_RUNTIME, &runtime));
    PARENT_EQ(clock >= shared[0], 1);
    PARENT_EQ(runtime >= shared[1], 1);
    shared[2] = clock;
    shared[3] = runtime;
    return TEST_PASS;
}

TLFS_GUEST(TL0802)
{
    SHARED[0] = rdmsr(MSR_CLOCK);
    SHARED[1] = rdmsr(MSR_VP_RUNTIME);
    PARENT_CALL(0);
    CHECK_GE(rdmsr(MSR_CLOCK), SHARED[2]);
    CHECK_GE(rdmsr(MSR_VP_RUNTIME), SHARED[3]);
}

TLFS_PROGRAM_TEST(TL0802, .privileges = TLFS_ACCESS_CLOCK | TLFS_ACCESS_VP_RUNTIME, .call = call)

REGISTER_TLFS_TEST(TL0802, test,
                   "Reference counter and VP runtime registers lie between two MSR reads",
                   TLFS_SPEC_V6_0B, "12.4");
