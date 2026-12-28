/* SPDX-License-Identifier: Apache-2.0 */
/*
 * TLFS 6.0b section 9.4 treats HV_FLUSH_NON_GLOBAL_MAPPINGS_ONLY as invalid for the address list
 * flush.
 */
#include "tlfs/program.h"

TLFS_GUEST(TL0376)
{
    ENABLE_HYPERCALLS();
    flush_input_ex(vp, FLUSH_NON_GLOBAL, SET_SPARSE, 1, 1);
    store(INPUT(vp) + 40, WINDOW(0));
    CHECK_EQ(STATUS(flush_list_ex(vp, 1, 1)), INVALID_PARAMETER);
}

TLFS_PROGRAM_TEST(TL0376, .privileges = TLFS_HV_ACCESS_HYPERCALL,
                  .hypercalls = TLFS_CALL_FLUSH | TLFS_CALL_EX_MASKS)

REGISTER_TLFS_TEST(TL0376, test,
                   "Ex list rejects NON_GLOBAL",
                   TLFS_SPEC_V6_0B, "9.4");
