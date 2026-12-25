/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 3.9 lets a simple hypercall modify only RAX. */
#include "tlfs/program.h"

TLFS_GUEST(TL0148)
{
    ENABLE_HYPERCALLS();
    flush_input(vp, read_cr3(), 0, 1);
    CHECK_EQ(STATUS(hypercall_dump(CALL_FLUSH_SPACE, INPUT(vp), OUTPUT(vp))), 0);
    CHECK_PRESERVED();
    CHECK_EQ(state->dump[12], INPUT(vp));
    CHECK_EQ(state->dump[13], OUTPUT(vp));
}

TLFS_PROGRAM_TEST(TL0148, .privileges = TLFS_HV_ACCESS_HYPERCALL, .hypercalls = TLFS_CALL_FLUSH)

REGISTER_TLFS_TEST(TL0148, test,
                   "Memory based hypercall leaves RBX, RBP, RSI, RDI and R9 to R15 unchanged",
                   TLFS_SPEC_V6_0B, "3.9");
