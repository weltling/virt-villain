/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 3.12 requires a rep start index below the rep count. */
#include "tlfs/program.h"

TLFS_GUEST(TL0408)
{
    ENABLE_HYPERCALLS();
    for (unsigned i = 0; i < 8; ++i)
        flush_entry(vp, i, WINDOW(i));
    flush_input(vp, read_cr3(), 0, 1);
    CHECK_EQ(STATUS(hypercall(CALL_FLUSH_LIST | CALL_REPS(2) | CALL_START(3), INPUT(vp), 0)),
             INVALID_INPUT);
    CHECK_EQ(STATUS(hypercall(CALL_FLUSH_LIST | CALL_REPS(2) | CALL_START(4095), INPUT(vp), 0)),
             INVALID_INPUT);
}

TLFS_PROGRAM_TEST(TL0408, .privileges = TLFS_HV_ACCESS_HYPERCALL, .hypercalls = TLFS_CALL_FLUSH)

REGISTER_TLFS_TEST(TL0408, test,
                   "Rep start index above the rep count fails",
                   TLFS_SPEC_V6_0B, "3.12");
