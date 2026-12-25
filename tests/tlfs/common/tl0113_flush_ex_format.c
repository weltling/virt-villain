/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 9.4 rejects an undefined processor set format. */
#include "tlfs/program.h"

TLFS_GUEST(TL0113)
{
    ENABLE_HYPERCALLS();
    flush_input_ex(vp, 0, 2, 1, 1);
    store(INPUT(vp) + 40, WINDOW(0));
    CHECK_EQ(STATUS(flush_space_ex(vp, 1)), INVALID_PARAMETER);
    CHECK_EQ(STATUS(flush_list_ex(vp, 1, 1)), INVALID_PARAMETER);
}

TLFS_PROGRAM_TEST(TL0113, .privileges = TLFS_HV_ACCESS_HYPERCALL,
                  .hypercalls = TLFS_CALL_FLUSH | TLFS_CALL_EX_MASKS)

REGISTER_TLFS_TEST(TL0113, test,
                   "Undefined set format gives INVALID_PARAMETER for both Ex flush calls",
                   TLFS_SPEC_V6_0B, "9.4");
