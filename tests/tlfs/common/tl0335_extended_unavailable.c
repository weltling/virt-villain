/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 3.14 requires extended hypercalls to be available in the capabilities. */
#include "tlfs/program.h"

TLFS_GUEST(TL0335)
{
    enum { CALL_QUERY_CAPABILITIES = 0x8001 };
    ENABLE_HYPERCALLS();
    CHECK_EQ(STATUS(hypercall(CALL_QUERY_CAPABILITIES, 0, OUTPUT(vp))), 0);
    uint64_t capabilities = load(OUTPUT(vp));
    for (unsigned i = 0; i < 5; ++i)
        if (!(capabilities & 1U << i))
            CHECK_NE(STATUS(hypercall(CALL_QUERY_CAPABILITIES + 1 + i, INPUT(vp), OUTPUT(vp))),
                     0);
}

TLFS_PROGRAM_TEST(TL0335, .privileges = TLFS_HV_ACCESS_HYPERCALL,
                  .call_privileges = TLFS_ACCESS_EXTENDED_CALLS)

REGISTER_TLFS_TEST(TL0335, test, "Extended call missing from the capabilities fails",
                   TLFS_SPEC_V6_0B, "3.14");
