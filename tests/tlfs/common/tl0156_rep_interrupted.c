/* SPDX-License-Identifier: Apache-2.0 */
/*
 * TLFS 6.0b section 3.3 lets interrupts in during a long call, which then continues where it
 * stopped.
 */
#include "tlfs/program.h"

TLFS_GUEST(TL0156)
{
    enum { LAST = (TLFS_STATE_PAGE - 24) / 8 - 1, CALLS = 300 };
    enum { APIC_LVT_TIMER = 0x320, APIC_INITIAL_COUNT = 0x380, APIC_DIVIDE = 0x3e0 };
    enum { LVT_PERIODIC = 1 << 17, DIVIDE_BY_1 = 0xb };
    ENABLE_HYPERCALLS();
    for (unsigned i = 0; i <= LAST; ++i)
        flush_entry(vp, i, WINDOW(i));
    apic_enable();
    apic_write(APIC_DIVIDE, DIVIDE_BY_1);
    apic_write(APIC_LVT_TIMER, LVT_PERIODIC | VECTOR_A);
    apic_write(APIC_INITIAL_COUNT, 200000);
    irq_on();
    for (unsigned i = 0; i < CALLS; ++i) {
        uint64_t result = flush_list(vp, read_cr3(), 0, 1, LAST + 1);
        CHECK_EQ(STATUS(result), 0);
        CHECK_EQ(REPS(result), LAST + 1);
    }
    WAIT(state->interrupts);
    irq_off();
}

TLFS_PROGRAM_TEST(TL0156, .privileges = TLFS_HV_ACCESS_HYPERCALL, .hypercalls = TLFS_CALL_FLUSH)

REGISTER_TLFS_TEST(TL0156, test, "Interrupts during long rep calls do not lose reps",
                   TLFS_SPEC_V6_0B, "3.3");
