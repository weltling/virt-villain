/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 4.2.2 requires a privilege flag for each group of hypercalls. */
#include "tlfs/program.h"

TLFS_GUEST(TL0588)
{
    enum { CALL_MAP_STATS = 0x006c, CALL_UNMAP_STATS = 0x006d };
    ENABLE_HYPERCALLS();
    store(INPUT(vp), PARTITION_SELF);
    CHECK_NE(STATUS(hypercall(CALL_MAP_STATS, INPUT(vp), OUTPUT(vp))), 0);
    CHECK_NE(STATUS(hypercall(CALL_UNMAP_STATS, INPUT(vp), OUTPUT(vp))), 0);
}

TLFS_PROGRAM_TEST(TL0588, .privileges = TLFS_HV_ACCESS_HYPERCALL,
                  .withheld_calls = TLFS_ACCESS_STATS)

REGISTER_TLFS_TEST(TL0588, test,
                   "HvMapStatsPage and HvUnmapStatsPage fail without AccessStats",
                   TLFS_SPEC_V6_0B, "4.2.2");
