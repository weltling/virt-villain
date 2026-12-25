/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b appendix A restricts this call to the parent or root partition. */
#include "tlfs/program.h"

TLFS_GUEST(TL0139)
{
    enum { CALL_DELETE_PARTITION = 0x0043 };
    ENABLE_HYPERCALLS();
    store(INPUT(vp), PARTITION_SELF);
    CHECK_NE(STATUS(hypercall(CALL_DELETE_PARTITION, INPUT(vp), 0)), 0);
    /* The partition is gone if the guest does not get this far. */
    delay(QUIET);
    CHECK_EQ(rdmsr(MSR_GUEST_OS_ID), OS_ID);
}

TLFS_PROGRAM_TEST(TL0139, .privileges = TLFS_HV_ACCESS_HYPERCALL)

REGISTER_TLFS_TEST(TL0139, test,
                   "HvDeletePartition on the own partition fails and the guest keeps running",
                   TLFS_SPEC_V6_0B, "App. A");
