/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 9.4 ignores AddressSpace when HV_FLUSH_ALL_VIRTUAL_ADDRESS_SPACES is set. */
#include "tlfs/program.h"

TLFS_GUEST(TL0094)
{
    ENABLE_HYPERCALLS();
    CHECK_LOCAL_REMAP(flush_space(vp, UINT64_MAX, FLUSH_ALL_SPACES, 1));
}

TLFS_PROGRAM_TEST(TL0094, .privileges = TLFS_HV_ACCESS_HYPERCALL, .hypercalls = TLFS_CALL_FLUSH)

REGISTER_TLFS_TEST(TL0094, test,
                   "ALL_VIRTUAL_ADDRESS_SPACES ignores an invalid AddressSpace and succeeds",
                   TLFS_SPEC_V6_0B, "9.4");
