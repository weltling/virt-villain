/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 3.9 lets only rep hypercalls modify RCX. */
#include "tlfs/program.h"

TLFS_GUEST(TL0153)
{
    ENABLE_HYPERCALLS();
    CHECK_EQ(STATUS(hypercall_dump(CALL_SPIN_WAIT | CALL_FAST, 1, 0)), 0);
    CHECK_EQ(state->dump[0], CALL_SPIN_WAIT | CALL_FAST);
}

TLFS_PROGRAM_TEST(TL0153, .privileges = TLFS_HV_ACCESS_HYPERCALL, .hypercalls = TLFS_CALL_SPIN_WAIT)

REGISTER_TLFS_TEST(TL0153, test, "Simple hypercall leaves RCX unchanged",
                   TLFS_SPEC_V6_0B, "3.9");
