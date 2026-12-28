/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 3.13 reserves bits 2 to 11 of the hypercall MSR. */
#include "tlfs/program.h"

TLFS_GUEST(TL0500)
{
    enum { CALL_UNASSIGNED = 0x0005 };
    enum { RESERVED = 0xffc };
    wrmsr(MSR_GUEST_OS_ID, OS_ID);
    wrmsr(MSR_HYPERCALL, (rdmsr(MSR_HYPERCALL) & RESERVED) | PAGE(0) | ENABLE);
    uint64_t value = rdmsr(MSR_HYPERCALL);
    CHECK_EQ(value & ~(uint64_t)RESERVED, PAGE(0) | ENABLE);
    CHECK_FAULT(try_wrmsr(state, MSR_HYPERCALL, value), 0);
    CHECK_EQ(rdmsr(MSR_HYPERCALL), value);
    CHECK_EQ(STATUS(hypercall_at(PAGE(0), CALL_UNASSIGNED, 0, 0)), INVALID_CODE);
}

TLFS_PROGRAM_TEST(TL0500, .privileges = TLFS_HV_ACCESS_HYPERCALL)

REGISTER_TLFS_TEST(TL0500, test,
                   "Hypercall MSR accepts the value that it returns",
                   TLFS_SPEC_V6_0B, "3.13");
