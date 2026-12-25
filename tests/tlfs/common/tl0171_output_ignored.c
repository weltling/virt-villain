/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 3.6 ignores the output GPA of a hypercall without output. */
#include "tlfs/program.h"

TLFS_GUEST(TL0171)
{
    ENABLE_HYPERCALLS();
    flush_input(vp, read_cr3(), 0, 1);
    CHECK_LOCAL_REMAP(hypercall(CALL_FLUSH_SPACE, INPUT(vp), OUTPUT(vp) + 3));
}

TLFS_PROGRAM_TEST(TL0171, .privileges = TLFS_HV_ACCESS_HYPERCALL, .hypercalls = TLFS_CALL_FLUSH)

REGISTER_TLFS_TEST(TL0171, test, "Misaligned output GPA is ignored by a call without output",
                   TLFS_SPEC_V6_0B, "3.6");
