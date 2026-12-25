/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 9.4 ignores listed addresses beyond the end of the GVA space. */
#include "tlfs/program.h"

TLFS_GUEST(TL0101)
{
    ENABLE_HYPERCALLS();
    flush_entry(vp, 0, UINT64_C(0x0000800000000000));
    uint64_t result = flush_list(vp, read_cr3(), 0, 1, 1);
    CHECK_EQ(STATUS(result), 0);
    CHECK_EQ(REPS(result), 1);
}

TLFS_PROGRAM_TEST(TL0101, .privileges = TLFS_HV_ACCESS_HYPERCALL, .hypercalls = TLFS_CALL_FLUSH)

REGISTER_TLFS_TEST(TL0101, test,
                   "Noncanonical list entry is ignored and the call reports all reps complete",
                   TLFS_SPEC_V6_0B, "9.4");
