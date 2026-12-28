/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 3.7 starts a rep hypercall at the element given by the rep start index. */
#include "tlfs/program.h"

TLFS_GUEST(TL0155)
{
    enum { COUNT = 3 };
    ENABLE_HYPERCALLS();
    register_input(vp);
    for (unsigned i = 0; i < COUNT; ++i)
        register_name(vp, i, REG_CR3);
    fill_page(OUTPUT(vp), MARK(0));
    uint64_t result = hypercall(CALL_GET_REGISTERS | CALL_REPS(COUNT) | CALL_START(1), INPUT(vp),
                                OUTPUT(vp));
    NEED_CALL(result);
    CHECK_EQ(STATUS(result), 0);
    CHECK_EQ(REPS(result), COUNT);
    CHECK_EQ(load(OUTPUT(vp)), MARK(0));
    CHECK_EQ(load(OUTPUT(vp) + 16), read_cr3());
    CHECK_EQ(load(OUTPUT(vp) + 32), read_cr3());
}

TLFS_PROGRAM_TEST(TL0155, .privileges = TLFS_HV_ACCESS_HYPERCALL,
                  .call_privileges = TLFS_ACCESS_VP_REGISTERS)

REGISTER_TLFS_TEST(TL0155, test,
                   "Rep start index makes the call process only the remaining elements",
                   TLFS_SPEC_V6_0B, "3.7");
