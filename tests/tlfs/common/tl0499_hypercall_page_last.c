/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 5.2.1 describes overlay pages, which cover whatever is mapped at their GPA. */
#include "tlfs/program.h"

TLFS_GUEST(TL0499)
{
    enum { CALL_UNASSIGNED = 0x0005 };
    const uint64_t last = PAGE(TLFS_PROGRAM_HEAP_PAGES - 1);
    fill_page(PAGE(TLFS_PROGRAM_HEAP_PAGES - 2), MARK(0));
    wrmsr(MSR_GUEST_OS_ID, OS_ID);
    wrmsr(MSR_HYPERCALL, last | ENABLE);
    CHECK_EQ(STATUS(hypercall_at(last, CALL_UNASSIGNED, 0, 0)), INVALID_CODE);
    CHECK_PAGE(PAGE(TLFS_PROGRAM_HEAP_PAGES - 2), MARK(0));
}

TLFS_PROGRAM_TEST(TL0499, .privileges = TLFS_HV_ACCESS_HYPERCALL)

REGISTER_TLFS_TEST(TL0499, test,
                   "Hypercall page at the last RAM page works",
                   TLFS_SPEC_V6_0B, "5.2.1");
