/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 11.10 describes messages and events that the parent sends to a SINT. */
#include "tlfs/parent.h"

static test_result_t call(struct tlfs_parent *parent, unsigned vp, unsigned code)
{
    static const uint16_t flags[] = {0, 1, 63, 2047};
    (void)code;
    for (unsigned i = 0; i < 4; ++i)
        PARENT_EQ(parent_signal(parent, vp, 1, flags[i]), 0);
    PARENT_EQ(parent_signal(parent, vp, 2, 5), 0);
    return TEST_PASS;
}

TLFS_GUEST(TL0938)
{
    SETUP_SINT1();
    wrmsr(MSR_SIEFP, PAGE(1) | ENABLE);
    wrmsr(MSR_SINT(2), VECTOR_B);
    PARENT_CALL(0);
    WAIT(load(PAGE(1) + 256) && load(PAGE(1) + 256 + 248) && load(PAGE(1) + 512));
    /* Flags 0, 1, 63 and 2047 of SINT1 and flag 5 of SINT2. */
    CHECK_EQ(load(PAGE(1) + 256), UINT64_C(1) << 63 | 3);
    CHECK_EQ(load(PAGE(1) + 256 + 248), UINT64_C(1) << 63);
    CHECK_EQ(load(PAGE(1) + 512), 1 << 5);
    CHECK_EQ(load(PAGE(1)), 0);
}

TLFS_PROGRAM_TEST(TL0938, .privileges = TLFS_ACCESS_SYNIC, .call = call)

REGISTER_TLFS_TEST(TL0938, test,
                   "Event flags set their own bits in the array of their SINT",
                   TLFS_SPEC_V6_0B, "11.10");
