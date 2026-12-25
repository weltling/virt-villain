/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 9.4 requires the reserved flush flags to be zero. */
#include "tlfs/program.h"

TLFS_GUEST(TL0106)
{
    ENABLE_HYPERCALLS();
    for (unsigned bit = 4; bit < 32; ++bit)
        CHECK_EQ(STATUS(flush_space(vp, read_cr3(), UINT64_C(1) << bit, 1)), INVALID_PARAMETER);
}

TLFS_PROGRAM_TEST(TL0106, .privileges = TLFS_HV_ACCESS_HYPERCALL, .hypercalls = TLFS_CALL_FLUSH)

REGISTER_TLFS_TEST(TL0106, test,
                   "Each reserved flag bit gives INVALID_PARAMETER for the address space flush",
                   TLFS_SPEC_V6_0B, "9.4");
