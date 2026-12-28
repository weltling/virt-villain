/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 7.9 describes the pending interruption register. */
#include "tlfs/parent.h"

static test_result_t call(struct tlfs_parent *parent, unsigned vp, unsigned code)
{
    (void)code;
    PARENT_TRY(parent_set(parent, vp, REG_PENDING_INTERRUPTION,
                          PENDING(PENDING_SOFTWARE_EXCEPTION, 3) | PENDING_LENGTH(1)));
    ++parent->data->shared[0];
    return TEST_PASS;
}

TLFS_GUEST(TL0844)
{
    state->fault = 0;
    TRY("outb %%al, %[port]; int3", :: "a"(TLFS_HOST_PARENT), [port] "i"(TLFS_STATE_HOST_PORT),
        TRY_INPUT : "r11", "memory", "cc");
    CHECK_FAULT(state->fault, 3);
    CHECK_EQ(SHARED[0], 1);
}

TLFS_PROGRAM_TEST(TL0844, .call = call)

REGISTER_TLFS_TEST(TL0844, test,
                   "Pending software exception is delivered",
                   TLFS_SPEC_V6_0B, "7.9");
