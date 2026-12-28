/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 3.12 requires an input GPA that is aligned to 8 bytes. */
#include "tlfs/program.h"

TLFS_GUEST(TL0396)
{
    ENABLE_HYPERCALLS();
    flush_input(vp, read_cr3(), 0, 1);
    flush_entry(vp, 0, WINDOW(0));
    for (unsigned i = 0; i < 4; ++i)
        store(PAGE(2) + 4 + 8 * i, load(INPUT(vp) + 8 * i));
    CHECK_EQ(STATUS(hypercall(CALL_FLUSH_LIST | CALL_REPS(1), PAGE(2) + 4, 0)), INVALID_ALIGNMENT);
}

TLFS_PROGRAM_TEST(TL0396, .privileges = TLFS_HV_ACCESS_HYPERCALL, .hypercalls = TLFS_CALL_FLUSH)

REGISTER_TLFS_TEST(TL0396, test,
                   "Misaligned input GPA fails for a rep call with one element",
                   TLFS_SPEC_V6_0B, "3.12");
