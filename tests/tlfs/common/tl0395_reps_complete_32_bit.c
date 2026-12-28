/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 3.7 returns the result value of a 32 bit caller in EDX:EAX. */
#include "tlfs/program.h"

TLFS_GUEST(TL0395)
{
    ENABLE_HYPERCALLS();
    flush_input(vp, read_cr3(), 0, 1);
    for (unsigned i = 0; i < 7; ++i)
        flush_entry(vp, i, WINDOW(i));
    state->regs32[REG32_EAX] = CALL_FLUSH_LIST;
    state->regs32[REG32_EDX] = 7;
    state->regs32[REG32_ECX] = (uint32_t)INPUT(vp);
    hypercall32(state, 0);
    CHECK_EQ(state->regs32[REG32_EAX] & 0xffff, 0);
    CHECK_EQ(state->regs32[REG32_EDX] & 0xfff, 7);
}

TLFS_PROGRAM_TEST(TL0395, .privileges = TLFS_HV_ACCESS_HYPERCALL, .hypercalls = TLFS_CALL_FLUSH)

REGISTER_TLFS_TEST(TL0395, test,
                   "Rep count in EDX of a 32 bit caller reports the completed reps in EDX",
                   TLFS_SPEC_V6_0B, "3.7");
