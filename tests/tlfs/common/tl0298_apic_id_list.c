/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 7.10 returns one VP index for each APIC ID in the input list. */
#include "tlfs/program.h"

TLFS_GUEST(TL0298)
{
    enum { APIC_ID = 0x20 };
    SHARED[vp] = apic_read(APIC_ID) >> 24;
    SHARED[2 + vp] = rdmsr(MSR_VP_INDEX);
    SYNC();
    if (vp == 0) {
        ENABLE_HYPERCALLS();
        store(INPUT(vp) + 16, SHARED[1]);
        store(INPUT(vp) + 24, SHARED[0]);
        uint64_t result = vp_index_from_apic(vp, 2);
        NEED_CALL(result);
        CHECK_EQ(STATUS(result), 0);
        CHECK_EQ(REPS(result), 2);
        CHECK_EQ(load32(OUTPUT(vp)), SHARED[3]);
        CHECK_EQ(load32(OUTPUT(vp) + 8), SHARED[2]);
    }
}

TLFS_PROGRAM_TEST(TL0298, .vps = 2,
                  .privileges = TLFS_HV_ACCESS_HYPERCALL | TLFS_HV_ACCESS_VP_INDEX)

REGISTER_TLFS_TEST(TL0298, test, "HvGetVpIndexFromApicId returns VP indices in input order",
                   TLFS_SPEC_V6_0B, "7.10");
