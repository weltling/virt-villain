/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b appendix A restricts this call to the parent or root partition. */
#include "tlfs/program.h"

TLFS_GUEST(TL0140)
{
    enum { CALL_SET_PROPERTY = 0x0045, PRIVILEGE_FLAGS = 0x00010000 };
    uint32_t before[4], after[4];
    ENABLE_HYPERCALLS();
    cpuid(TLFS_HV_CPUID_FEATURES, before);
    store(INPUT(vp), PARTITION_SELF);
    store(INPUT(vp) + 8, PRIVILEGE_FLAGS);
    store(INPUT(vp) + 16, UINT64_MAX);
    CHECK_NE(STATUS(hypercall(CALL_SET_PROPERTY, INPUT(vp), 0)), 0);
    cpuid(TLFS_HV_CPUID_FEATURES, after);
    for (unsigned i = 0; i < 4; ++i)
        CHECK_EQ(after[i], before[i]);
}

TLFS_PROGRAM_TEST(TL0140, .privileges = TLFS_HV_ACCESS_HYPERCALL)

REGISTER_TLFS_TEST(TL0140, test,
                   "HvSetPartitionProperty cannot raise the privileges of the own partition",
                   TLFS_SPEC_V6_0B, "App. A");
