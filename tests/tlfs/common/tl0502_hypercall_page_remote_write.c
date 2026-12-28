/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 3.13 makes the hypercall page read only for the guest. */
#include "tlfs/program.h"

TLFS_GUEST(TL0502)
{
    /* Without CR4.MCE a machine check shuts the VP down. */
    write_cr4(read_cr4() | 1U << 6);
    if (vp == 0)
        ENABLE_HYPERCALLS();
    SYNC();
    uint64_t before = load(TLFS_HYPERCALL_PAGE);
    if (vp == 1) {
        uint32_t fault = try_store(state, TLFS_HYPERCALL_PAGE, ~before);
        if (fault != VECTOR_MC)
            CHECK_GP(fault);
        SHARED[0] = 1;
    } else {
        /* The machine check can reach every VP. */
        TRY("0: pause; cmpq $0, (%[flag]); je 0b", :: [flag] "r"(&SHARED[0]), TRY_INPUT
            : "r11", "memory", "cc");
    }
    SYNC();
    CHECK_EQ(load(TLFS_HYPERCALL_PAGE), before);
}

TLFS_PROGRAM_TEST(TL0502, .vps = 2, .privileges = TLFS_HV_ACCESS_HYPERCALL)

REGISTER_TLFS_TEST(TL0502, test,
                   "Write by VP1 to the hypercall page faults",
                   TLFS_SPEC_V6_0B, "3.13");
