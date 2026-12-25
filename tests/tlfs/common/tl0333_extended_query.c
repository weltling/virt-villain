/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 3.14 reports the extended hypercalls and ignores the unused input GPA. */
#include "tlfs/program.h"

TLFS_GUEST(TL0333)
{
    enum { CALL_QUERY_CAPABILITIES = 0x8001 };
    ENABLE_HYPERCALLS();
    store(OUTPUT(vp), UINT64_MAX);
    CHECK_EQ(STATUS(hypercall(CALL_QUERY_CAPABILITIES, 3, OUTPUT(vp))), 0);
    CHECK_EQ(load(OUTPUT(vp)) >> 5, 0);
}

TLFS_PROGRAM_TEST(TL0333, .privileges = TLFS_HV_ACCESS_HYPERCALL,
                  .call_privileges = TLFS_ACCESS_EXTENDED_CALLS)

REGISTER_TLFS_TEST(TL0333, test,
                   "HvExtCallQueryCapabilities succeeds and ignores a misaligned input GPA",
                   TLFS_SPEC_V6_0B, "3.14");
