/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 3.13 makes the hypercall page read only for the guest. */
#include "tlfs/program.h"

TLFS_GUEST(TL0501)
{
    /* Without CR4.MCE a machine check shuts the VP down. */
    write_cr4(read_cr4() | 1U << 6);
    ENABLE_HYPERCALLS();
    uint64_t before = load(TLFS_HYPERCALL_PAGE);
    state->fault = 0;
    TRY("lock xaddq %[value], (%[address])", :: [value] "r"(UINT64_C(1)),
        [address] "r"((uint64_t)TLFS_HYPERCALL_PAGE), TRY_INPUT : "r11", "memory", "cc");
    if (state->fault != VECTOR_MC)
        CHECK_GP(state->fault);
    CHECK_EQ(load(TLFS_HYPERCALL_PAGE), before);
}

TLFS_PROGRAM_TEST(TL0501, .privileges = TLFS_HV_ACCESS_HYPERCALL)

REGISTER_TLFS_TEST(TL0501, test,
                   "Atomic write to the hypercall page faults",
                   TLFS_SPEC_V6_0B, "3.13");
