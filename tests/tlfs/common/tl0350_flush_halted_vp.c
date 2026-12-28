/* SPDX-License-Identifier: Apache-2.0 */
/*
 * TLFS 6.0b section 9.4 guarantees that the flush has taken effect on the target VP when the call
 * returns.
 */
#include "tlfs/program.h"

TLFS_GUEST(TL0350)
{
    apic_enable();
    share_apic_id(vp);
    if (vp == 0) {
        ENABLE_HYPERCALLS();
        store(PAGE(0), MARK(0));
        store(PAGE(1), MARK(1));
        map(0, PAGE(0) | PTE_RW);
    }
    SYNC();
    if (vp == 1) {
        CHECK_EQ(load(WINDOW(0)), MARK(0));
        SHARED[0] = 1;
        while (!state->interrupts)
            halt();
        CHECK_EQ(load(WINDOW(0)), MARK(1));
    } else {
        WAIT(SHARED[0]);
        delay(QUIET);
        map(0, PAGE(1) | PTE_RW);
        CHECK_EQ(STATUS(flush_space(vp, read_cr3(), 0, 2)), 0);
        send_ipi(1, VECTOR_A);
    }
    SYNC();
}

TLFS_PROGRAM_TEST(TL0350, .vps = 2, .privileges = TLFS_HV_ACCESS_HYPERCALL,
                  .hypercalls = TLFS_CALL_FLUSH)

REGISTER_TLFS_TEST(TL0350, test,
                   "Flush reaches a VP that is halted when it wakes",
                   TLFS_SPEC_V6_0B, "9.4");
