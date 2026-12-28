/* SPDX-License-Identifier: Apache-2.0 */
/*
 * TLFS 6.0b section 9.4 guarantees that the flush has taken effect on the target VP when the call
 * returns.
 */
#include "tlfs/program.h"

TLFS_HANDLER(TL0352)
{
    SHARED[2] = load(WINDOW(0));
    SHARED[0] = 1;
    while (!SHARED[1])
        pause_cpu();
    SHARED[3] = load(WINDOW(0));
}

TLFS_GUEST(TL0352)
{
    apic_enable();
    if (vp == 0) {
        ENABLE_HYPERCALLS();
        store(PAGE(0), MARK(0));
        store(PAGE(1), MARK(1));
        map(0, PAGE(0) | PTE_RW);
    }
    SYNC();
    if (vp == 1) {
        SET_HANDLER(TL0352);
        self_ipi(VECTOR_A);
        EXPECT_INTERRUPTS(1);
        CHECK_EQ(SHARED[2], MARK(0));
        CHECK_EQ(SHARED[3], MARK(1));
    } else {
        WAIT(SHARED[0]);
        map(0, PAGE(1) | PTE_RW);
        CHECK_EQ(STATUS(flush_space(vp, read_cr3(), 0, 2)), 0);
        SHARED[1] = 1;
    }
    SYNC();
}

TLFS_PROGRAM_TEST(TL0352, .vps = 2, .privileges = TLFS_HV_ACCESS_HYPERCALL,
                  .hypercalls = TLFS_CALL_FLUSH)

REGISTER_TLFS_TEST(TL0352, test,
                   "Flush reaches a VP inside an interrupt handler",
                   TLFS_SPEC_V6_0B, "9.4");
