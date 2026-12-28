/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 3.12 only reads the input parameters of a hypercall. */
#include "tlfs/program.h"

TLFS_GUEST(TL0414)
{
    ENABLE_HYPERCALLS();
    flush_input(vp, read_cr3(), 0, 1);
    flush_entry(vp, 0, WINDOW(0));
    uint64_t before[4];
    for (unsigned i = 0; i < 4; ++i)
        before[i] = load(INPUT(vp) + 8 * i);
    CHECK_EQ(STATUS(hypercall(CALL_FLUSH_LIST | UINT64_C(1) << 63, INPUT(vp), 0)), INVALID_INPUT);
    for (unsigned i = 0; i < 4; ++i)
        CHECK_EQ(load(INPUT(vp) + 8 * i), before[i]);
}

TLFS_PROGRAM_TEST(TL0414, .privileges = TLFS_HV_ACCESS_HYPERCALL, .hypercalls = TLFS_CALL_FLUSH)

REGISTER_TLFS_TEST(TL0414, test,
                   "Failed call leaves its input page unchanged",
                   TLFS_SPEC_V6_0B, "3.12");
