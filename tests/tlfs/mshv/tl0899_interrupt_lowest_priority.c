/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 10.5 describes virtual interrupts that the parent requests. */
#include "tlfs/parent.h"

static test_result_t call(struct tlfs_parent *parent, unsigned vp, unsigned code)
{
    (void)vp;
    (void)code;
    PARENT_EQ(parent_assert(parent, INTERRUPT_LOWEST_PRIORITY | INTERRUPT_LOGICAL, 3, VECTOR_A), 0);
    return TEST_PASS;
}

TLFS_GUEST(TL0899)
{
    enum { APIC_LDR = 0xd0, APIC_DFR = 0xe0 };
    apic_enable();
    apic_write(APIC_DFR, 0xffffffff);
    apic_write(APIC_LDR, 0x01000000 << vp);
    SYNC();
    if (vp == 0)
        PARENT_CALL(0);
    SYNC();
    irq_on();
    delay(QUIET);
    irq_off();
    SYNC();
    CHECK_EQ(TLFS_DATA->vp[0].interrupts + TLFS_DATA->vp[1].interrupts, 1);
}

TLFS_PROGRAM_TEST(TL0899, .vps = 2, .lapic = true, .call = call)

REGISTER_TLFS_TEST(TL0899, test,
                   "Lowest priority interrupt reaches exactly one VP",
                   TLFS_SPEC_V6_0B, "10.5");
