/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 4.2.2 requires a privilege flag for each group of hypercalls. */
#include "tlfs/program.h"

TLFS_GUEST(TL0587)
{
    enum { CALL_POST_DEBUG = 0x0069, CALL_RETRIEVE_DEBUG = 0x006a, CALL_RESET_DEBUG = 0x006b };
    ENABLE_HYPERCALLS();
    store(INPUT(vp), PARTITION_SELF);
    CHECK_NE(STATUS(hypercall(CALL_POST_DEBUG, INPUT(vp), OUTPUT(vp))), 0);
    CHECK_NE(STATUS(hypercall(CALL_RETRIEVE_DEBUG, INPUT(vp), OUTPUT(vp))), 0);
    CHECK_NE(STATUS(hypercall(CALL_RESET_DEBUG, INPUT(vp), OUTPUT(vp))), 0);
}

TLFS_PROGRAM_TEST(TL0587, .privileges = TLFS_HV_ACCESS_HYPERCALL,
                  .withheld_calls = TLFS_ACCESS_DEBUGGING)

REGISTER_TLFS_TEST(TL0587, test,
                   "Debug hypercalls fail without the Debugging privilege",
                   TLFS_SPEC_V6_0B, "4.2.2");
