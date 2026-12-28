/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 3.12 requires an input GPA that is aligned to 8 bytes. */
#include "tlfs/program.h"

TLFS_GUEST(TL0398)
{
    ENABLE_HYPERCALLS();
    apic_enable();
    store(PAGE(2) + 4, VECTOR_A);
    store(PAGE(2) + 12, 1);
    CHECK_EQ(STATUS(hypercall(CALL_IPI, PAGE(2) + 4, 0)), INVALID_ALIGNMENT);
    EXPECT_QUIET();
}

TLFS_PROGRAM_TEST(TL0398, .privileges = TLFS_HV_ACCESS_HYPERCALL,
                  .hypercalls = TLFS_CALL_CLUSTER_IPI)

REGISTER_TLFS_TEST(TL0398, test,
                   "Misaligned input GPA fails for the cluster IPI",
                   TLFS_SPEC_V6_0B, "3.12");
