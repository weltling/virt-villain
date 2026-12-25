/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b appendix A restricts this call to the parent or root partition. */
#include "tlfs/program.h"

TLFS_GUEST(TL0143)
{
    enum { CALL_READ_GPA = 0x0053, CALL_WRITE_GPA = 0x0054, BYTES = 8 };
    ENABLE_HYPERCALLS();
    store(PAGE(1), MARK(0));
    store(INPUT(vp), PARTITION_SELF);
    store(INPUT(vp) + 8, (uint64_t)BYTES << 32);
    store(INPUT(vp) + 16, PAGE(1));
    store(INPUT(vp) + 24, 0);
    store(INPUT(vp) + 32, MARK(1));
    CHECK_NE(STATUS(hypercall(CALL_READ_GPA, INPUT(vp), OUTPUT(vp))), 0);
    CHECK_NE(load(OUTPUT(vp) + 8), MARK(0));
    CHECK_NE(STATUS(hypercall(CALL_WRITE_GPA, INPUT(vp), OUTPUT(vp))), 0);
    CHECK_EQ(load(PAGE(1)), MARK(0));
}

TLFS_PROGRAM_TEST(TL0143, .privileges = TLFS_HV_ACCESS_HYPERCALL)

REGISTER_TLFS_TEST(TL0143, test,
                   "HvReadGpa and HvWriteGpa fail and leave the output and target unchanged",
                   TLFS_SPEC_V6_0B, "App. A");
