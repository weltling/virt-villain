/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b appendix A restricts this call to the parent or root partition. */
#include "tlfs/program.h"

TLFS_GUEST(TL0141)
{
    enum { CALL_MAP_GPA_PAGES = 0x004b, READ_WRITE_EXECUTE = 0xf };
    ENABLE_HYPERCALLS();
    fill_page(PAGE(1), MARK(0));
    store(INPUT(vp), PARTITION_SELF);
    store(INPUT(vp) + 8, PAGE(1) >> 12);
    store(INPUT(vp) + 16, READ_WRITE_EXECUTE);
    store(INPUT(vp) + 24, PAGE(2) >> 12);
    CHECK_NE(STATUS(hypercall(CALL_MAP_GPA_PAGES | CALL_REPS(1), INPUT(vp), 0)), 0);
    CHECK_PAGE(PAGE(1), MARK(0));
}

TLFS_PROGRAM_TEST(TL0141, .privileges = TLFS_HV_ACCESS_HYPERCALL)

REGISTER_TLFS_TEST(TL0141, test,
                   "HvMapGpaPages fails and the guest memory at the target GPA is unchanged",
                   TLFS_SPEC_V6_0B, "App. A");
