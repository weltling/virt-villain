/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 5.2.1 describes overlay pages, which cover whatever is mapped at their GPA. */
#include "tlfs/program.h"

TLFS_GUEST(TL0494)
{
    enum { CALL_UNASSIGNED = 0x0005 };
    /* A 2 MiB page at 8 MiB maps the first guest RAM. */
    const uint64_t large = 0x800000;
    store(TLFS_STATE_BASE + 2 * TLFS_STATE_PAGE + 8 * (large >> 21), PTE_LARGE | PTE_RW);
    for (unsigned i = 0; i < 3; ++i)
        fill_page(PAGE(i), MARK(i << 16));
    CHECK_EQ(load(large + PAGE(1)), MARK(1 << 16));
    wrmsr(MSR_GUEST_OS_ID, OS_ID);
    wrmsr(MSR_HYPERCALL, PAGE(1) | ENABLE);
    CHECK_EQ(STATUS(hypercall_at(large + PAGE(1), CALL_UNASSIGNED, 0, 0)), INVALID_CODE);
    CHECK_PAGE(large + PAGE(0), MARK(0));
    CHECK_PAGE(large + PAGE(2), MARK(2 << 16));
}

TLFS_PROGRAM_TEST(TL0494, .privileges = TLFS_HV_ACCESS_HYPERCALL)

REGISTER_TLFS_TEST(TL0494, test,
                   "Hypercall page inside a 2 MiB mapping covers only its own page",
                   TLFS_SPEC_V6_0B, "5.2.1");
