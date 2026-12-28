/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 3.7 requires the reserved bits of the hypercall input value to be zero. */
#include "tlfs/program.h"

TLFS_GUEST(TL0405)
{
    ENABLE_HYPERCALLS();
    flush_input(vp, read_cr3(), 0, 1);
    flush_entry(vp, 0, WINDOW(0));
    for (unsigned bit = 44; bit <= 47; ++bit) {
        CHECK_EQ(STATUS(hypercall(CALL_FLUSH_SPACE | UINT64_C(1) << bit, INPUT(vp), 0)),
                 INVALID_INPUT);
        CHECK_EQ(STATUS(hypercall(CALL_FLUSH_LIST | CALL_REPS(1) | UINT64_C(1) << bit, INPUT(vp),
                                  0)), INVALID_INPUT);
    }
}

TLFS_PROGRAM_TEST(TL0405, .privileges = TLFS_HV_ACCESS_HYPERCALL, .hypercalls = TLFS_CALL_FLUSH)

REGISTER_TLFS_TEST(TL0405, test,
                   "Each reserved bit from 44 to 47 fails",
                   TLFS_SPEC_V6_0B, "3.7");
