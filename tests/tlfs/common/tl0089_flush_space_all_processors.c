/* SPDX-License-Identifier: Apache-2.0 */
/*
 * TLFS 6.0b section 9.4 applies a flush to all VPs and ignores the mask when
 * HV_FLUSH_ALL_PROCESSORS is set.
 */
#include "tlfs/program.h"

TLFS_GUEST(TL0089)
{
    if (vp == 0)
        ENABLE_HYPERCALLS();
    CHECK_REMOTE_REMAP(flush_space(vp, read_cr3(), FLUSH_ALL_PROCESSORS, 1));
}

TLFS_PROGRAM_TEST(TL0089, .vps = 2, .privileges = TLFS_HV_ACCESS_HYPERCALL,
                  .hypercalls = TLFS_CALL_FLUSH)

REGISTER_TLFS_TEST(TL0089, test, "ALL_PROCESSORS address space flush reaches VP1",
                   TLFS_SPEC_V6_0B, "9.4");
