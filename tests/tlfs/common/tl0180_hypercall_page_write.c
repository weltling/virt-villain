/* SPDX-License-Identifier: Apache-2.0 */
/*
 * TLFS 6.0b section 3.13 raises #GP for a write to the hypercall page, while section 8.8 names
 * #MC.
 */
#include "tlfs/program.h"

TLFS_GUEST(TL0180)
{
    /* Without CR4.MCE a machine check shuts the VP down. */
    write_cr4(read_cr4() | 1U << 6);
    ENABLE_HYPERCALLS();
    uint64_t before = load(TLFS_HYPERCALL_PAGE);
    uint32_t fault = try_store(state, TLFS_HYPERCALL_PAGE, ~before);
    if (fault != VECTOR_MC)
        CHECK_GP(fault);
    CHECK_EQ(load(TLFS_HYPERCALL_PAGE), before);
}

TLFS_PROGRAM_TEST(TL0180, .privileges = TLFS_HV_ACCESS_HYPERCALL)

REGISTER_TLFS_TEST(TL0180, test,
                   "Write to the hypercall page faults and leaves its contents unchanged",
                   TLFS_SPEC_V6_0B, "3.13");
