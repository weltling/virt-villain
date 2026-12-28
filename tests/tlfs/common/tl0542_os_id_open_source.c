/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 2.6 describes the fields of the guest OS ID. */
#include "tlfs/program.h"

TLFS_GUEST(TL0542)
{
    /* OS type */
    wrmsr(MSR_GUEST_OS_ID, UINT64_C(0xff) << 56);
    CHECK_EQ(rdmsr(MSR_GUEST_OS_ID), UINT64_C(0xff) << 56);
    /* OS ID */
    wrmsr(MSR_GUEST_OS_ID, UINT64_C(0x80ff) << 48);
    CHECK_EQ(rdmsr(MSR_GUEST_OS_ID), UINT64_C(0x80ff) << 48);
    /* Version */
    wrmsr(MSR_GUEST_OS_ID, UINT64_C(0x8000ffffffff) << 16);
    CHECK_EQ(rdmsr(MSR_GUEST_OS_ID), UINT64_C(0x8000ffffffff) << 16);
    /* Build number */
    wrmsr(MSR_GUEST_OS_ID, UINT64_C(1) << 63 | 0xffff);
    CHECK_EQ(rdmsr(MSR_GUEST_OS_ID), UINT64_C(1) << 63 | 0xffff);
    /* All fields */
    wrmsr(MSR_GUEST_OS_ID, UINT64_MAX);
    CHECK_EQ(rdmsr(MSR_GUEST_OS_ID), UINT64_MAX);
}

TLFS_PROGRAM_TEST(TL0542, .privileges = TLFS_HV_ACCESS_HYPERCALL)

REGISTER_TLFS_TEST(TL0542, test,
                   "Guest OS ID keeps every field of the open source format",
                   TLFS_SPEC_V6_0B, "2.6");
