/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 3.9 lets a rep hypercall modify only the rep start index in RCX. */
#include "tlfs/program.h"

TLFS_GUEST(TL0152)
{
    enum { COUNT = 3 };
    ENABLE_HYPERCALLS();
    flush_input(vp, read_cr3(), 0, 1);
    for (unsigned i = 0; i < COUNT; ++i)
        flush_entry(vp, i, WINDOW(i));
    uint64_t control = CALL_FLUSH_LIST | CALL_REPS(COUNT);
    CHECK_EQ(REPS(hypercall_dump(control, INPUT(vp), 0)), COUNT);
    /* A completed call can leave the index alone because nothing resumes it. */
    if (state->dump[0] != control)
        CHECK_EQ(state->dump[0], control | CALL_START(COUNT));
}

TLFS_PROGRAM_TEST(TL0152, .privileges = TLFS_HV_ACCESS_HYPERCALL, .hypercalls = TLFS_CALL_FLUSH)

REGISTER_TLFS_TEST(TL0152, test, "Rep hypercall changes only the rep start index in RCX",
                   TLFS_SPEC_V6_0B, "3.9");
