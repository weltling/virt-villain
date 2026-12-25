/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 3.9 keeps RDX and R8 unchanged when they carry fast hypercall input. */
#include "tlfs/program.h"

TLFS_GUEST(TL0150)
{
    ENABLE_HYPERCALLS();
    CHECK_EQ(STATUS(hypercall_dump(CALL_SPIN_WAIT | CALL_FAST, 1, MARK(0))), 0);
    CHECK_PRESERVED();
    CHECK_EQ(state->dump[12], 1);
    CHECK_EQ(state->dump[13], MARK(0));
}

TLFS_PROGRAM_TEST(TL0150, .privileges = TLFS_HV_ACCESS_HYPERCALL, .hypercalls = TLFS_CALL_SPIN_WAIT)

REGISTER_TLFS_TEST(TL0150, test, "Fast hypercall leaves RDX and R8 unchanged",
                   TLFS_SPEC_V6_0B, "3.9");
