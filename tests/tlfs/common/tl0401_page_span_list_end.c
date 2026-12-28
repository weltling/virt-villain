/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 3.12 forbids input that crosses a page. */
#include "tlfs/program.h"

TLFS_GUEST(TL0401)
{
    /* The page has room for 509 elements after the header. */
    ENABLE_HYPERCALLS();
    for (unsigned i = 0; i < 509; ++i)
        flush_entry(vp, i, WINDOW(0));
    store(INPUT(vp) + TLFS_STATE_PAGE, WINDOW(0));
    CHECK_EQ(STATUS(flush_list(vp, read_cr3(), 0, 1, 510)), INVALID_ALIGNMENT);
}

TLFS_PROGRAM_TEST(TL0401, .privileges = TLFS_HV_ACCESS_HYPERCALL, .hypercalls = TLFS_CALL_FLUSH)

REGISTER_TLFS_TEST(TL0401, test,
                   "List that starts on the page but ends beyond it fails",
                   TLFS_SPEC_V6_0B, "3.12");
