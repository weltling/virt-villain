/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 7.3 allows a late report of an invalid value when the VP resumes. */
#include "tlfs/parent.h"

struct invalid {
    uint32_t name;
    uint64_t low, high;
};

static const struct invalid cases[] = {
    {MSHV_CR3, UINT64_C(1) << 62, 0},
    {MSHV_CR4, UINT64_C(0x6a0) | UINT64_C(1) << 40, 0},
    {REG_CR8, 16, 0},
    {MSHV_EFER, 0xd04, 0},
    {REG_DR6, UINT64_C(0x1ffff0ff0), 0},
    {REG_DR7, UINT64_C(0x100000400), 0},
    {REG_PAT, 2, 0},
    {REG_XFEM, 2, 0},
    {REG_LSTAR, UINT64_C(1) << 60, 0},
    {REG_KERNEL_GS, UINT64_C(1) << 60, 0},
    {REG_SYSENTER_EIP, UINT64_C(1) << 60, 0},
    {MSHV_GDTR, UINT64_C(0xffff) << 48, UINT64_C(1) << 60},
    {MSHV_FS, UINT64_C(1) << 60, UINT64_C(0xc093001000000000) | UINT32_MAX},
    {MSHV_RFLAGS, UINT64_C(1) << 40 | 2, 0},
};
static union hv_register_value saved;
static uint32_t name;

static test_result_t prepare(struct tlfs_parent *parent)
{
    parent->data->shared[0] = sizeof(cases) / sizeof(*cases);
    return TEST_PASS;
}

static test_result_t call(struct tlfs_parent *parent, unsigned vp, unsigned code)
{
    union hv_register_value value = {.words = {cases[code].low, cases[code].high}}, now;
    if (parent->data->shared[1])
        TFAIL("register 0x%x runs with an invalid value", name);
    name = cases[code].name;
    PARENT_TRY(parent_get_value(parent, vp, name, &saved));
    if (parent_write_value(parent, vp, name, value))
        return TEST_PASS;
    /* The hypervisor may ignore the reserved bits or report them when the VP resumes. */
    PARENT_TRY(parent_get_value(parent, vp, name, &now));
    if (memcmp(&now, &value, sizeof(now)))
        return parent_set_value(parent, vp, name, saved);
    parent->data->shared[1] = 1;
    return TEST_PASS;
}

static test_result_t message(struct tlfs_parent *parent, unsigned vp,
                             const struct parent_message *message)
{
    PARENT_EQ(message->type, MESSAGE_INVALID_REGISTER);
    PARENT_EQ(parent->data->shared[1], 1);
    parent->data->shared[1] = 0;
    return parent_set_value(parent, vp, name, saved);
}

TLFS_GUEST(TL0821)
{
    for (unsigned i = 0; i < SHARED[0]; ++i)
        PARENT_CALL(i);
}

TLFS_PROGRAM_TEST(TL0821, .message = message, .call = call, .prepare = prepare)

REGISTER_TLFS_TEST(TL0821, test,
                   "Reserved bits and invalid addresses in registers are never used",
                   TLFS_SPEC_V6_0B, "7.3");
