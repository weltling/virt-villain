/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 11.8 lets the guest preserve the reserved bits of SIMP and SIEFP. */
#include "tlfs/program.h"

TLFS_GUEST(TL0430)
{
    enum { RESERVED = 0xffe };
    wrmsr(MSR_SIMP, (rdmsr(MSR_SIMP) & RESERVED) | PAGE(0) | ENABLE);
    wrmsr(MSR_SIEFP, (rdmsr(MSR_SIEFP) & RESERVED) | PAGE(1) | ENABLE);
    uint64_t simp = rdmsr(MSR_SIMP), siefp = rdmsr(MSR_SIEFP);
    CHECK_EQ(simp & ~(uint64_t)RESERVED, PAGE(0) | ENABLE);
    CHECK_EQ(siefp & ~(uint64_t)RESERVED, PAGE(1) | ENABLE);
    /* A write of the value that was read must not fault or change anything. */
    CHECK_FAULT(try_wrmsr(state, MSR_SIMP, simp), 0);
    CHECK_FAULT(try_wrmsr(state, MSR_SIEFP, siefp), 0);
    CHECK_EQ(rdmsr(MSR_SIMP), simp);
    CHECK_EQ(rdmsr(MSR_SIEFP), siefp);
}

TLFS_PROGRAM_TEST(TL0430, .privileges = TLFS_ACCESS_SYNIC)

REGISTER_TLFS_TEST(TL0430, test,
                   "SIMP and SIEFP accept the value that they return",
                   TLFS_SPEC_V6_0B, "11.8");
