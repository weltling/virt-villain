/* SPDX-License-Identifier: Apache-2.0 */
/*
 * TLFS 6.0b section 9.4 guarantees that flushes on other VPs have taken effect when the call
 * returns.
 */
#include "tlfs/program.h"

TLFS_GUEST(TL0081)
{
    if (vp == 0)
        ENABLE_HYPERCALLS();
    if (vp == 0)
        flush_entry(vp, 0, WINDOW(0));
    CHECK_REMOTE_REMAP(flush_list(vp, read_cr3(), 0, 2, 1));
}

TLFS_PROGRAM_TEST(TL0081, .vps = 2, .privileges = TLFS_HV_ACCESS_HYPERCALL,
                  .hypercalls = TLFS_CALL_FLUSH)

REGISTER_TLFS_TEST(TL0081, test, "Remote address list flush makes a new mapping visible on VP1",
                   TLFS_SPEC_V6_0B, "9.4");
