/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 8.7 lets the parent read and write the registers of a virtual processor. */
#include "tlfs/parent.h"

static test_result_t call(struct tlfs_parent *parent, unsigned vp, unsigned code)
{
    (void)code;
    return parent_set(parent, vp, REG_TSC, UINT64_C(1) << 60);
}

TLFS_GUEST(TL0798)
{
    CHECK_LT(rdtsc(), UINT64_C(1) << 60);
    PARENT_CALL(0);
    uint64_t tsc = rdtsc();
    CHECK_GE(tsc, UINT64_C(1) << 60);
    CHECK_LT(tsc, (UINT64_C(1) << 60) + TIMEOUT);
}

TLFS_PROGRAM_TEST(TL0798, .call = call)

REGISTER_TLFS_TEST(TL0798, test,
                   "TSC register set by the parent moves the guest TSC",
                   TLFS_SPEC_V6_0B, "8.7");
