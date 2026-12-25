/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 7.10 returns the index of a VP that has not started yet. */
#include "tlfs/program.h"

TLFS_GUEST(TL0297)
{
    if (vp == 0) {
        ENABLE_HYPERCALLS();
        store(INPUT(vp) + 16, 1);
        store(OUTPUT(vp), UINT64_MAX);
        uint64_t result = vp_index_from_apic(vp, 1);
        NEED_CALL(result);
        CHECK_EQ(STATUS(result), 0);
        CHECK_EQ(load32(OUTPUT(vp)), 1);
        start_input(vp);
        CHECK_EQ(STATUS(start_vp1(vp)), 0);
    }
    SYNC();
}

TLFS_PROGRAM_TEST(TL0297, .vps = 2, .privileges = TLFS_HV_ACCESS_HYPERCALL,
                  .call_privileges = TLFS_ACCESS_START_VP, .startup = true)

REGISTER_TLFS_TEST(TL0297, test, "HvGetVpIndexFromApicId finds VP1 before it starts",
                   TLFS_SPEC_V6_0B, "7.10");
