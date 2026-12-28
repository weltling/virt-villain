/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 5.2.1 describes overlay pages, which cover whatever is mapped at their GPA. */
#include "tlfs/program.h"

TLFS_GUEST(TL0496)
{
    enum { CALL_UNASSIGNED = 0x0005 };
    if (vp == 0)
        ENABLE_HYPERCALLS();
    SYNC();
    if (vp == 0) {
        for (unsigned i = 0; i < 2000; ++i)
            CHECK_EQ(STATUS(hypercall(CALL_UNASSIGNED, 0, 0)), INVALID_CODE);
        SHARED[0] = 1;
    } else {
        for (unsigned i = 0; i < 512; ++i)
            store(PAGE(0) + 8 * i, load(TLFS_HYPERCALL_PAGE + 8 * i));
        while (!SHARED[0]) {
            for (unsigned i = 0; i < 512; ++i)
                CHECK_EQ(load(TLFS_HYPERCALL_PAGE + 8 * i), load(PAGE(0) + 8 * i));
        }
    }
}

TLFS_PROGRAM_TEST(TL0496, .vps = 2, .privileges = TLFS_HV_ACCESS_HYPERCALL)

REGISTER_TLFS_TEST(TL0496, test,
                   "Hypercall page keeps working while VP1 reads it",
                   TLFS_SPEC_V6_0B, "5.2.1");
