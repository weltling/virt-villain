/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 7.8.7 defines the VP assist page and its EOI assist field. */
#include "tlfs/program.h"

TLFS_GUEST(TL0509)
{
    enum { RESERVED = 0xffe };
    wrmsr(MSR_ASSIST, (rdmsr(MSR_ASSIST) & RESERVED) | PAGE(0) | ENABLE);
    uint64_t value = rdmsr(MSR_ASSIST);
    CHECK_EQ(value & ~(uint64_t)RESERVED, PAGE(0) | ENABLE);
    CHECK_FAULT(try_wrmsr(state, MSR_ASSIST, value), 0);
    CHECK_EQ(rdmsr(MSR_ASSIST), value);
}

TLFS_PROGRAM_TEST(TL0509, .privileges = TLFS_ACCESS_APIC)

REGISTER_TLFS_TEST(TL0509, test,
                   "VP assist MSR accepts the value that it returns",
                   TLFS_SPEC_V6_0B, "7.8.7");
