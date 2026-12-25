/* SPDX-License-Identifier: Apache-2.0 */
/*
 * TLFS 6.0b section 9.4 treats HV_FLUSH_NON_GLOBAL_MAPPINGS_ONLY as invalid for the address list
 * flush.
 */
#include "tlfs/program.h"

TLFS_GUEST(TL0107)
{
    ENABLE_HYPERCALLS();
    flush_entry(vp, 0, WINDOW(0));
    CHECK_EQ(STATUS(flush_list(vp, read_cr3(), FLUSH_NON_GLOBAL, 1, 1)), INVALID_PARAMETER);
}

TLFS_PROGRAM_TEST(TL0107, .privileges = TLFS_HV_ACCESS_HYPERCALL, .hypercalls = TLFS_CALL_FLUSH)

REGISTER_TLFS_TEST(TL0107, test, "NON_GLOBAL gives INVALID_PARAMETER for the address list flush",
                   TLFS_SPEC_V6_0B, "9.4");
