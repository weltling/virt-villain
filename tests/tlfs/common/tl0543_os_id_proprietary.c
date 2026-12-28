/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 2.6 describes the fields of the guest OS ID. */
#include "tlfs/program.h"

TLFS_GUEST(TL0543)
{
    /* Vendor ID */
    wrmsr(MSR_GUEST_OS_ID, UINT64_C(0x7fff) << 48);
    CHECK_EQ(rdmsr(MSR_GUEST_OS_ID), UINT64_C(0x7fff) << 48);
    /* OS ID */
    wrmsr(MSR_GUEST_OS_ID, UINT64_C(0xff) << 40);
    CHECK_EQ(rdmsr(MSR_GUEST_OS_ID), UINT64_C(0xff) << 40);
    /* Major version */
    wrmsr(MSR_GUEST_OS_ID, UINT64_C(0xff) << 32);
    CHECK_EQ(rdmsr(MSR_GUEST_OS_ID), UINT64_C(0xff) << 32);
    /* Minor version */
    wrmsr(MSR_GUEST_OS_ID, UINT64_C(0xff) << 24);
    CHECK_EQ(rdmsr(MSR_GUEST_OS_ID), UINT64_C(0xff) << 24);
    /* Service version */
    wrmsr(MSR_GUEST_OS_ID, UINT64_C(0xff) << 16);
    CHECK_EQ(rdmsr(MSR_GUEST_OS_ID), UINT64_C(0xff) << 16);
    /* Build number */
    wrmsr(MSR_GUEST_OS_ID, UINT64_C(0xffff));
    CHECK_EQ(rdmsr(MSR_GUEST_OS_ID), UINT64_C(0xffff));
    /* All fields */
    wrmsr(MSR_GUEST_OS_ID, UINT64_MAX >> 1);
    CHECK_EQ(rdmsr(MSR_GUEST_OS_ID), UINT64_MAX >> 1);
}

TLFS_PROGRAM_TEST(TL0543, .privileges = TLFS_HV_ACCESS_HYPERCALL)

REGISTER_TLFS_TEST(TL0543, test,
                   "Guest OS ID keeps every field of the proprietary format",
                   TLFS_SPEC_V6_0B, "2.6");
