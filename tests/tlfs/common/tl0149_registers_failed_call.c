/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 3.9 lets a hypercall modify only RAX, also when it fails. */
#include "tlfs/program.h"

TLFS_GUEST(TL0149)
{
    enum { CALL_UNASSIGNED = 0x0005 };
    ENABLE_HYPERCALLS();
    CHECK_EQ(STATUS(hypercall_dump(CALL_UNASSIGNED, INPUT(vp), OUTPUT(vp))), INVALID_CODE);
    CHECK_PRESERVED();
    CHECK_EQ(state->dump[12], INPUT(vp));
    CHECK_EQ(state->dump[13], OUTPUT(vp));
}

TLFS_PROGRAM_TEST(TL0149, .privileges = TLFS_HV_ACCESS_HYPERCALL)

REGISTER_TLFS_TEST(TL0149, test, "Failed hypercall leaves the same registers unchanged",
                   TLFS_SPEC_V6_0B, "3.9");
