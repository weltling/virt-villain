/* SPDX-License-Identifier: Apache-2.0 */
/*
 * TLFS 6.0b section 10.5 describes an interrupt that the call sends to the APICs of the selected
 * VPs.
 */
#include "tlfs/program.h"

TLFS_GUEST(TL0476)
{
    apic_enable();
    if (vp == 0)
        ENABLE_HYPERCALLS();
    SYNC();
    for (uint32_t i = 1; i <= 20; ++i) {
        if (vp == 0) {
            store(INPUT(vp), VECTOR_A);
            store(INPUT(vp) + 8, 2);
            uint64_t result = i & 1 ? hypercall(CALL_IPI, INPUT(vp), 0) : cluster_ipi(VECTOR_A, 2);
            CHECK_EQ(STATUS(result), 0);
        } else {
            EXPECT_INTERRUPTS(i);
        }
        SYNC();
    }
}

TLFS_PROGRAM_TEST(TL0476, .vps = 2, .privileges = TLFS_HV_ACCESS_HYPERCALL,
                  .hypercalls = TLFS_CALL_CLUSTER_IPI)

REGISTER_TLFS_TEST(TL0476, test,
                   "Memory and fast form reach the same VP",
                   TLFS_SPEC_V6_0B, "10.5");
