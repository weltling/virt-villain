/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 15.13 lists the parent intercepts of control register accesses. */
#include "tlfs/parent.h"

static test_result_t prepare(struct tlfs_parent *parent)
{
    PARENT_TRY(parent_set(parent, 0, REG_CR0_MASK, 1 << 18));
    PARENT_TRY(parent_set(parent, 0, REG_CR4_MASK, 1 << 2));
    return parent_set(parent, 0, REG_CR_INTERCEPT, 3);
}

static test_result_t call(struct tlfs_parent *parent, unsigned vp, unsigned code)
{
    (void)code;
    return parent_set(parent, vp, REG_CR_INTERCEPT, 0);
}

static test_result_t message(struct tlfs_parent *parent, unsigned vp,
                             const struct parent_message *message)
{
    PARENT_EQ(message->type, MESSAGE_REGISTER);
    ++parent->data->shared[0];
    return parent_skip(parent, vp, message);
}

TLFS_GUEST(TL1339)
{
    enum { CR0_AM = 1 << 18, CR0_NE = 1 << 5, CR4_TSD = 1 << 2, CR4_DE = 1 << 3 };
    uint64_t cr0;
    __asm__ volatile ("mov %%cr0, %0" : "=r"(cr0));
    /* Only AM and TSD are in the masks. */
    __asm__ volatile ("mov %0, %%cr0" :: "r"(cr0 & ~(uint64_t)CR0_NE));
    __asm__ volatile ("mov %0, %%cr0" :: "r"(cr0));
    write_cr4(read_cr4() | CR4_DE);
    CHECK_EQ(read_cr4() & CR4_DE, CR4_DE);
    CHECK_EQ(SHARED[0], 0);
    __asm__ volatile ("mov %0, %%cr0" :: "r"(cr0 | CR0_AM));
    CHECK_EQ(SHARED[0], 1);
    write_cr4(read_cr4() | CR4_TSD);
    CHECK_EQ(SHARED[0], 2);
    PARENT_CALL(0);
    __asm__ volatile ("mov %0, %%cr0" :: "r"(cr0 | CR0_AM));
    write_cr4(read_cr4() | CR4_TSD);
    CHECK_EQ(SHARED[0], 2);
    CHECK_EQ(read_cr4() & CR4_TSD, CR4_TSD);
}

TLFS_PROGRAM_TEST(TL1339, .message = message, .call = call, .prepare = prepare)

REGISTER_TLFS_TEST(TL1339, test,
                   "Control register intercepts follow their masks and can be removed",
                   TLFS_SPEC_V6_0B, "15.13");
