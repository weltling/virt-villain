/* SPDX-License-Identifier: Apache-2.0 */
/*
 * TLFS 6.0b section 12.7 defines the reference TSC page and how a guest computes the time from
 * it.
 */
#include "tlfs/program.h"

TLFS_GUEST(TL0506)
{
    enum { RESERVED = 0xffe };
    wrmsr(MSR_TSC_PAGE, (rdmsr(MSR_TSC_PAGE) & RESERVED) | PAGE(0) | ENABLE);
    uint64_t value = rdmsr(MSR_TSC_PAGE);
    CHECK_EQ(value & ~(uint64_t)RESERVED, PAGE(0) | ENABLE);
    CHECK_FAULT(try_wrmsr(state, MSR_TSC_PAGE, value), 0);
    CHECK_EQ(rdmsr(MSR_TSC_PAGE), value);
}

TLFS_PROGRAM_TEST(TL0506, .privileges = TLFS_ACCESS_CLOCK | TLFS_ACCESS_TSC_PAGE)

REGISTER_TLFS_TEST(TL0506, test,
                   "Reference TSC MSR accepts the value that it returns",
                   TLFS_SPEC_V6_0B, "12.7");
