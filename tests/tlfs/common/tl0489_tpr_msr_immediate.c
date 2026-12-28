/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 10.2.3 gives access to the task priority register of the APIC. */
#include "tlfs/program.h"

TLFS_GUEST(TL0489)
{
    apic_enable();
    irq_on();
    for (uint32_t i = 0; i < 1000; ++i) {
        wrmsr(MSR_TPR, VECTOR_A & 0xf0);
        self_ipi(VECTOR_A);
        CHECK_EQ(state->interrupts, i);
        CHECK_EQ(apic_pending(VECTOR_A), 1);
        wrmsr(MSR_TPR, 0);
        CHECK_EQ(state->interrupts, i + 1);
    }
    irq_off();
}

TLFS_PROGRAM_TEST(TL0489, .privileges = TLFS_ACCESS_APIC)

REGISTER_TLFS_TEST(TL0489, test,
                   "TPR MSR write takes effect before the next instruction",
                   TLFS_SPEC_V6_0B, "10.2.3");
