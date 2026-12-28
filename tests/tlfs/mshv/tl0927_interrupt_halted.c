/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 10.5 describes virtual interrupts that the parent requests. */
#include "tlfs/parent.h"

static test_result_t call(struct tlfs_parent *parent, unsigned vp, unsigned code)
{
    (void)vp;
    (void)code;
    PARENT_EQ(parent_assert(parent, INTERRUPT_FIXED, parent->data->shared[8 + 1], VECTOR_A), 0);
    return TEST_PASS;
}

TLFS_GUEST(TL0927)
{
    apic_enable();
    share_apic_id(vp);
    SYNC();
    if (vp == 1) {
        for (uint32_t i = 1; i <= 100; ++i) {
            SHARED[0] = i;
            while (state->interrupts < i)
                halt();
        }
    } else {
        for (uint32_t i = 1; i <= 100; ++i) {
            WAIT(SHARED[0] == i);
            delay(20000);
            PARENT_CALL(0);
            WAIT(TLFS_DATA->vp[1].interrupts == i);
        }
    }
    SYNC();
}

TLFS_PROGRAM_TEST(TL0927, .vps = 2, .lapic = true, .call = call)

REGISTER_TLFS_TEST(TL0927, test,
                   "Interrupt wakes a halted VP",
                   TLFS_SPEC_V6_0B, "10.5");
