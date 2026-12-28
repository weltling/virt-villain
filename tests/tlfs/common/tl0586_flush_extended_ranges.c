/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 16.8 selects the format of the list entries by a flag. */
#include "tlfs/program.h"

TLFS_GUEST(TL0586)
{
    enum { FLUSH_EXTENDED_RANGES = 8 };
    ENABLE_HYPERCALLS();
    /* Without the large page bit the format matches the ordinary one. */
    flush_entry(vp, 0, WINDOW(0));
    CHECK_LOCAL_REMAP(flush_list(vp, read_cr3(), FLUSH_EXTENDED_RANGES, 1, 1));
    /* One additional page. */
    flush_entry(vp, 0, WINDOW(1) - TLFS_STATE_PAGE + 1);
    CHECK_LOCAL_REMAP(flush_list(vp, read_cr3(), FLUSH_EXTENDED_RANGES, 1, 1));
}

TLFS_PROGRAM_TEST(TL0586, .privileges = TLFS_HV_ACCESS_HYPERCALL, .hypercalls = TLFS_CALL_FLUSH,
                  .features = TLFS_FEATURE_EXTENDED_RANGES)

REGISTER_TLFS_TEST(TL0586, test,
                   "Address list flush accepts the extended range format",
                   TLFS_SPEC_V6_0B, "16.8");
