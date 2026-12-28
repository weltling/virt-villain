/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 7.9 describes the pending interruption register. */
#include "tlfs/parent.h"

static test_result_t call(struct tlfs_parent *parent, unsigned vp, unsigned code)
{
    return parent_set(parent, vp, REG_PENDING_INTERRUPTION,
                      code ? PENDING(PENDING_EXCEPTION, VECTOR_UD)
                           : PENDING(PENDING_EXCEPTION, VECTOR_GP) | PENDING_ERROR_CODE(0x5678));
}

TLFS_GUEST(TL0841)
{
#define TRY_PARENT_CALL(code) do { \
        state->fault = 0; \
        TRY("outb %%al, %[port]", :: "a"(TLFS_HOST_PARENT + (code)), \
            [port] "i"(TLFS_STATE_HOST_PORT), TRY_INPUT : "r11", "memory", "cc"); \
    } while (0)
        TRY_PARENT_CALL(0);
        CHECK_FAULT(state->fault, VECTOR_GP);
        CHECK_EQ(state->fault_code, 0x5678);
        /* A misplaced error code would break the frame of this exception. */
        TRY_PARENT_CALL(1);
        CHECK_FAULT(state->fault, VECTOR_UD);
        CHECK_EQ(state->fault_code, 0);
}

TLFS_PROGRAM_TEST(TL0841, .call = call)

REGISTER_TLFS_TEST(TL0841, test,
                   "Pending exception is delivered with and without an error code",
                   TLFS_SPEC_V6_0B, "7.9");
