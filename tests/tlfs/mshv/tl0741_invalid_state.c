/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 7.3 reports an invalid register value when the VP resumes. */
#include "tlfs/parent.h"

static union hv_register_value saved;
static uint32_t name;

static test_result_t call(struct tlfs_parent *parent, unsigned vp, unsigned code)
{
    static const struct {
        uint32_t name;
        uint64_t clear, set;
    } cases[] = {
        /* Paging without protection, long mode without PAE and an unusable code segment. */
        {MSHV_CR0, 1, 0},
        {MSHV_CR4, 1 << 5, 0},
        {MSHV_CS, UINT64_C(0x80) << 48, 0},
    };
    union hv_register_value value;
    unsigned word = cases[code].name == MSHV_CS;
    name = cases[code].name;
    PARENT_TRY(parent_get_value(parent, vp, name, &saved));
    value = saved;
    value.words[word] = (value.words[word] & ~cases[code].clear) | cases[code].set;
    /* The hypervisor may also reject the value at once. */
    if (parent_write_value(parent, vp, name, value))
        ++parent->data->shared[1];
    return TEST_PASS;
}

static test_result_t message(struct tlfs_parent *parent, unsigned vp,
                             const struct parent_message *message)
{
    PARENT_EQ(message->type, MESSAGE_INVALID_REGISTER);
    PARENT_EQ(message->invalid.vp_index, vp);
    ++parent->data->shared[0];
    return parent_set_value(parent, vp, name, saved);
}

TLFS_GUEST(TL0741)
{
    for (unsigned i = 0; i < 3; ++i)
        PARENT_CALL(i);
    CHECK_EQ(SHARED[0] + SHARED[1], 3);
}

TLFS_PROGRAM_TEST(TL0741, .message = message, .call = call)

REGISTER_TLFS_TEST(TL0741, test,
                   "Invalid register state is reported on resume and can be corrected",
                   TLFS_SPEC_V6_0B, "7.3");
