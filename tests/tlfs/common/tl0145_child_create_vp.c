/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b appendix A restricts this call to the parent or root partition. */
#include "tlfs/program.h"

TLFS_GUEST(TL0145)
{
    enum { CALL_CREATE_VP = 0x004e, CALL_DELETE_VP = 0x004f };
    if (vp == 0) {
        ENABLE_HYPERCALLS();
        store(INPUT(vp), PARTITION_SELF);
        store(INPUT(vp) + 8, 2);
        CHECK_NE(STATUS(hypercall(CALL_CREATE_VP, INPUT(vp), 0)), 0);
        store(INPUT(vp) + 8, 1);
        CHECK_NE(STATUS(hypercall(CALL_DELETE_VP, INPUT(vp), 0)), 0);
    }
    /* VP1 must still run. */
    SYNC();
}

TLFS_PROGRAM_TEST(TL0145, .vps = 2, .privileges = TLFS_HV_ACCESS_HYPERCALL)

REGISTER_TLFS_TEST(TL0145, test, "HvCreateVp and HvDeleteVp fail and both VPs keep running",
                   TLFS_SPEC_V6_0B, "App. A");
