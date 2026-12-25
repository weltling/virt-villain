/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 9.4 rejects a zero processor mask without HV_FLUSH_ALL_PROCESSORS. */
#include "tlfs/program.h"

TLFS_GUEST(TL0104)
{
    ENABLE_HYPERCALLS();
    CHECK_EQ(STATUS(flush_space(vp, read_cr3(), 0, 0)), INVALID_PARAMETER);
}

TLFS_PROGRAM_TEST(TL0104, .privileges = TLFS_HV_ACCESS_HYPERCALL, .hypercalls = TLFS_CALL_FLUSH)

REGISTER_TLFS_TEST(TL0104, test, "Address space flush rejects a zero processor mask",
                   TLFS_SPEC_V6_0B, "9.4");
