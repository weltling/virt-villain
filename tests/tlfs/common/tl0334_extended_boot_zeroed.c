/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 9.4 reports a region of guest memory that was zeroed at creation. */
#include "tlfs/program.h"

TLFS_GUEST(TL0334)
{
    enum { CALL_QUERY_CAPABILITIES = 0x8001, CALL_BOOT_ZEROED = 0x8002 };
    ENABLE_HYPERCALLS();
    CHECK_EQ(STATUS(hypercall(CALL_QUERY_CAPABILITIES, 0, OUTPUT(vp))), 0);
    if (!(load(OUTPUT(vp)) & 1))
        UNSUPPORTED();
    CHECK_EQ(STATUS(hypercall(CALL_BOOT_ZEROED, 0, OUTPUT(vp))), 0);
    uint64_t start = load(OUTPUT(vp)), end = start + load(OUTPUT(vp) + 8) * TLFS_STATE_PAGE;
    if (start == end)
        UNSUPPORTED();
    CHECK_GE(start, TLFS_STATE_BASE);
    CHECK_LE(end, TLFS_STATE_BASE + TLFS_STATE_SIZE);
}

TLFS_PROGRAM_TEST(TL0334, .privileges = TLFS_HV_ACCESS_HYPERCALL,
                  .call_privileges = TLFS_ACCESS_EXTENDED_CALLS)

REGISTER_TLFS_TEST(TL0334, test, "HvExtCallGetBootZeroedMemory reports a region inside RAM",
                   TLFS_SPEC_V6_0B, "9.4");
