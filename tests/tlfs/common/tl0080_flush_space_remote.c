/* SPDX-License-Identifier: Apache-2.0 */
/*
 * TLFS 6.0b section 9.4 guarantees that flushes on other VPs have taken effect when the call
 * returns.
 */
#include "tlfs/program.h"

TLFS_GUEST(TL0080)
{
    if (vp == 0)
        ENABLE_HYPERCALLS();
    CHECK_REMOTE_REMAP(flush_space(vp, read_cr3(), 0, 2));
}

TLFS_PROGRAM_TEST(TL0080, .vps = 2, .privileges = TLFS_HV_ACCESS_HYPERCALL,
                  .hypercalls = TLFS_CALL_FLUSH)

REGISTER_TLFS_TEST(TL0080, test, "Remote address space flush makes a new mapping visible on VP1",
                   TLFS_SPEC_V6_0B, "9.4");
