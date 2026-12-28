/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 5.2.1 describes overlay pages, which cover whatever is mapped at their GPA. */
#include "tlfs/program.h"

TLFS_GUEST(TL0493)
{
    enum { CALL_UNASSIGNED = 0x0005 };
    ENABLE_HYPERCALLS();
    map(0, TLFS_HYPERCALL_PAGE | PTE_RW);
    for (unsigned i = 0; i < TLFS_STATE_PAGE; i += 8)
        CHECK_EQ(load(WINDOW(0) + i), load(TLFS_HYPERCALL_PAGE + i));
    CHECK_EQ(STATUS(hypercall_at(WINDOW(0), CALL_UNASSIGNED, 0, 0)), INVALID_CODE);
    CHECK_EQ(STATUS(hypercall(CALL_UNASSIGNED, 0, 0)), INVALID_CODE);
}

TLFS_PROGRAM_TEST(TL0493, .privileges = TLFS_HV_ACCESS_HYPERCALL)

REGISTER_TLFS_TEST(TL0493, test,
                   "Hypercall page is visible through two virtual addresses",
                   TLFS_SPEC_V6_0B, "5.2.1");
