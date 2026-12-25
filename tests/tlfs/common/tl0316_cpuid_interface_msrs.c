/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 3.13 derives three implemented MSRs from the Hv#1 signature. */
#include "tlfs/program.h"

TLFS_GUEST(TL0316)
{
    uint64_t value;
    CHECK_FAULT(try_rdmsr(state, MSR_GUEST_OS_ID, &value), 0);
    CHECK_FAULT(try_rdmsr(state, MSR_HYPERCALL, &value), 0);
    CHECK_FAULT(try_rdmsr(state, MSR_VP_INDEX, &value), 0);
    CHECK_EQ(value, vp);
}

TLFS_PROGRAM_TEST(TL0316, .privileges = TLFS_HV_ACCESS_HYPERCALL | TLFS_HV_ACCESS_VP_INDEX)

REGISTER_TLFS_TEST(TL0316, test,
                   "Hv#1 interface provides the guest OS ID, hypercall and VP index MSRs",
                   TLFS_SPEC_V6_0B, "3.13");
