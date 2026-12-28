/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 10.5 describes virtual interrupts that the parent requests. */
#include "tlfs/parent.h"

static const struct {
    const char *name;
    uint64_t control, destination;
    uint32_t vector;
} cases[] = {
    {"vector above 255", INTERRUPT_FIXED, 0, 0x100},
    {"vector with an NMI", INTERRUPT_NMI, 0, VECTOR_A},
    {"reserved control bit", INTERRUPT_FIXED | UINT64_C(1) << 40, 0, VECTOR_A},
    {"undefined type", 2, 0, VECTOR_A},
};

static test_result_t call(struct tlfs_parent *parent, unsigned vp, unsigned code)
{
    unsigned accepted = 0;
    (void)vp;
    (void)code;
    for (unsigned i = 0; i < sizeof(cases) / sizeof(*cases); ++i) {
        if (!parent_assert(parent, cases[i].control, cases[i].destination, cases[i].vector)) {
            printf("tlfs-interrupt accepted: %s\n", cases[i].name);
            ++accepted;
        }
    }
    PARENT_EQ(accepted, 0);
    return TEST_PASS;
}

TLFS_GUEST(TL0923)
{
    apic_enable();
    PARENT_CALL(0);
    EXPECT_QUIET();
    CHECK_EQ(state->nmis, 0);
}

TLFS_PROGRAM_TEST(TL0923, .lapic = true, .call = call)

REGISTER_TLFS_TEST(TL0923, test,
                   "Interrupt requests with invalid fields are rejected",
                   TLFS_SPEC_V6_0B, "10.5");
