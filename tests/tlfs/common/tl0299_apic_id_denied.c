/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 7.10 returns HV_STATUS_ACCESS_DENIED without the AccessVpIndex privilege. */
#include "tlfs/program.h"

TLFS_GUEST(TL0299)
{
    ENABLE_HYPERCALLS();
    store(INPUT(vp) + 16, 0);
    uint64_t result = vp_index_from_apic(vp, 1);
    NEED_CALL(result);
    CHECK_EQ(STATUS(result), ACCESS_DENIED);
}

TLFS_PROGRAM_TEST(TL0299, .privileges = TLFS_HV_ACCESS_HYPERCALL,
                  .withheld = TLFS_HV_ACCESS_VP_INDEX)

REGISTER_TLFS_TEST(TL0299, test,
                   "HvGetVpIndexFromApicId returns ACCESS_DENIED without AccessVpIndex",
                   TLFS_SPEC_V6_0B, "7.10");
