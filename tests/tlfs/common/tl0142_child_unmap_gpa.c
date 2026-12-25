/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b appendix A restricts this call to the parent or root partition. */
#include "tlfs/program.h"

TLFS_GUEST(TL0142)
{
    enum { CALL_UNMAP_GPA_PAGES = 0x004c };
    ENABLE_HYPERCALLS();
    fill_page(PAGE(1), MARK(0));
    store(INPUT(vp), PARTITION_SELF);
    store(INPUT(vp) + 8, PAGE(1) >> 12);
    store(INPUT(vp) + 16, 0);
    CHECK_NE(STATUS(hypercall(CALL_UNMAP_GPA_PAGES | CALL_REPS(1), INPUT(vp), 0)), 0);
    CHECK_PAGE(PAGE(1), MARK(0));
}

TLFS_PROGRAM_TEST(TL0142, .privileges = TLFS_HV_ACCESS_HYPERCALL)

REGISTER_TLFS_TEST(TL0142, test, "HvUnmapGpaPages fails and the page stays accessible",
                   TLFS_SPEC_V6_0B, "App. A");
