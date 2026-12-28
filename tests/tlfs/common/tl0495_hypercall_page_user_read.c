/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 5.2.1 describes overlay pages, which cover whatever is mapped at their GPA. */
#include "tlfs/program.h"

TLFS_GUEST(TL0495)
{
    ENABLE_HYPERCALLS();
    CHECK_EQ(TRY_USER(state, "mov (%%rax), %%rax", TLFS_HYPERCALL_PAGE), 0);
}

TLFS_PROGRAM_TEST(TL0495, .privileges = TLFS_HV_ACCESS_HYPERCALL, .user = true)

REGISTER_TLFS_TEST(TL0495, test,
                   "Hypercall page is readable from user mode",
                   TLFS_SPEC_V6_0B, "5.2.1");
