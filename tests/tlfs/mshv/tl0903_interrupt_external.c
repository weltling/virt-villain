/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 10.5 describes virtual interrupts that the parent requests. */
#include "tlfs/parent.h"

static test_result_t call(struct tlfs_parent *parent, unsigned vp, unsigned code)
{
    enum { CALL_CLEAR_VIRTUAL_INTERRUPT = 0x0056 };
    const uint64_t partition = 0;
    (void)vp;
    if (code == 2) {
        PARENT_EQ(parent_hypercall(parent, -1, CALL_CLEAR_VIRTUAL_INTERRUPT, 0, &partition,
                                   sizeof(partition), NULL, 0), 0);
        return TEST_PASS;
    }
    parent->data->shared[0] = parent_assert(parent, INTERRUPT_EXTERNAL, 0,
                                            code ? VECTOR_B : VECTOR_A);
    if (!code)
        PARENT_EQ(parent->data->shared[0], 0);
    return TEST_PASS;
}

TLFS_GUEST(TL0903)
{
    enum { APIC_LINT0 = 0x350, EXTERNAL = 0x700 };
    apic_enable();
    apic_write(APIC_LINT0, EXTERNAL);
    PARENT_CALL(0);
    EXPECT_INTERRUPTS(1);
    CHECK_EQ(state->vectors[0], VECTOR_A);
    /* The local APIC does not take part in the delivery. */
    CHECK_EQ(state->in_service, 0);
    /* The next request needs a clear of the acknowledgment. */
    PARENT_CALL(1);
    CHECK_EQ(SHARED[0], ACKNOWLEDGED);
    PARENT_CALL(2);
    PARENT_CALL(1);
    CHECK_EQ(SHARED[0], 0);
    /* The processor priority does not hold back an external interrupt. */
    apic_write(APIC_TPR, 0xf0);
    EXPECT_INTERRUPTS(2);
    CHECK_EQ(state->vectors[1], VECTOR_B);
}

TLFS_PROGRAM_TEST(TL0903, .lapic = true, .call = call)

REGISTER_TLFS_TEST(TL0903, test,
                   "External interrupt is acknowledged and cleared before the next one",
                   TLFS_SPEC_V6_0B, "10.5");
