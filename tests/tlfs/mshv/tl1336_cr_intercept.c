/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 15.13 lists the parent intercepts of control register accesses. */
#include "tlfs/parent.h"

enum { CR0_AM = 1 << 18, CR4_TSD = 1 << 2, CR4_OSXSAVE = 1 << 18 };

static test_result_t prepare(struct tlfs_parent *parent)
{
    PARENT_TRY(parent_set(parent, 0, REG_CR0_MASK, UINT64_MAX));
    PARENT_TRY(parent_set(parent, 0, REG_CR4_MASK, UINT64_MAX));
    return parent_set(parent, 0, REG_CR_INTERCEPT, 3);
}

static test_result_t call(struct tlfs_parent *parent, unsigned vp, unsigned code)
{
    /* Only XCR0 from here on. */
    (void)code;
    return parent_set(parent, vp, REG_CR_INTERCEPT, 4);
}

static test_result_t message(struct tlfs_parent *parent, unsigned vp,
                             const struct parent_message *message)
{
    unsigned step = (unsigned)parent->data->shared[0]++;
    static const uint32_t names[] = {MSHV_CR0, MSHV_CR0, MSHV_CR4, REG_XFEM};
    PARENT_EQ(message->type, MESSAGE_REGISTER);
    PARENT_EQ(message->reg.name, names[step & 3]);
    PARENT_EQ(message->header.intercept_access_type, HV_INTERCEPT_ACCESS_WRITE);
    PARENT_EQ(message->reg.value, parent->data->shared[1]);
    if (step == 1)
        PARENT_TRY(parent_set(parent, vp, MSHV_CR0, message->reg.value));
    return parent_skip(parent, vp, message);
}

TLFS_GUEST(TL1336)
{
    uint32_t regs[4];
    uint64_t cr0;
    __asm__ volatile ("mov %%cr0, %0" : "=r"(cr0));
    SHARED[1] = cr0 | CR0_AM;
    __asm__ volatile ("mov %0, %%cr0" :: "r"(cr0 | CR0_AM));
    CHECK_EQ(SHARED[0], 1);
    /* The parent discards the first write and completes the second one. */
    uint64_t now;
    __asm__ volatile ("mov %%cr0, %0" : "=r"(now));
    CHECK_EQ(now, cr0);
    __asm__ volatile ("mov %0, %%cr0" :: "r"(cr0 | CR0_AM));
    __asm__ volatile ("mov %%cr0, %0" : "=r"(now));
    CHECK_EQ(now, cr0 | CR0_AM);
    SHARED[1] = read_cr4() | CR4_TSD;
    write_cr4(SHARED[1]);
    CHECK_EQ(SHARED[0], 3);
    CHECK_EQ(read_cr4() & CR4_TSD, 0);
    cpuid(1, regs);
    if (!(regs[2] >> 26 & 1))
        UNSUPPORTED();
    PARENT_CALL(0);
    write_cr4(read_cr4() | CR4_OSXSAVE);
    SHARED[1] = 3;
    __asm__ volatile ("xsetbv" :: "a"(3), "d"(0), "c"(0));
    CHECK_EQ(SHARED[0], 4);
}

TLFS_PROGRAM_TEST(TL1336, .message = message, .call = call, .prepare = prepare)

REGISTER_TLFS_TEST(TL1336, test,
                   "Writes to CR0, CR4 and XCR0 are reported and completed by the parent",
                   TLFS_SPEC_V6_0B, "15.13");
