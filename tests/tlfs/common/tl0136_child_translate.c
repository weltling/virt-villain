/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 9.4 lets only the parent translate addresses of a partition. */
#include "tlfs/program.h"

TLFS_GUEST(TL0136)
{
    enum { CALL_TRANSLATE = 0x0052, VALIDATE_READ = 1 };
    ENABLE_HYPERCALLS();
    store(INPUT(vp), PARTITION_SELF);
    store(INPUT(vp) + 8, 0);
    store(INPUT(vp) + 16, VALIDATE_READ);
    store(INPUT(vp) + 24, PAGE(0) >> 12);
    uint64_t result = hypercall(CALL_TRANSLATE, INPUT(vp), OUTPUT(vp));
    NEED_CALL(result);
    CHECK_EQ(STATUS(result), ACCESS_DENIED);
}

TLFS_PROGRAM_TEST(TL0136, .privileges = TLFS_HV_ACCESS_HYPERCALL)

REGISTER_TLFS_TEST(TL0136, test,
                   "HvTranslateVirtualAddress on the own partition returns ACCESS_DENIED",
                   TLFS_SPEC_V6_0B, "9.4");
