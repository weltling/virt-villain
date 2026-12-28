/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 3.6 reads the input and writes the output of a hypercall in guest memory. */
#include "tlfs/parent.h"

static test_result_t call(struct tlfs_parent *parent, unsigned vp, unsigned code)
{
    (void)vp;
    (void)code;
    PARENT_EQ(parent_map(parent, NO_RAM(1), ACCESS_READ) != NULL, 1);
    return TEST_PASS;
}

static test_result_t message(struct tlfs_parent *parent, unsigned vp,
                             const struct parent_message *message)
{
    unsigned step = (unsigned)parent->data->shared[0]++;
    PARENT_EQ(message->type, step == 2 ? MESSAGE_GPA_INTERCEPT : MESSAGE_UNMAPPED_GPA);
    PARENT_EQ(message->memory.gpa / TLFS_STATE_PAGE, NO_RAM(step ? 1 : 0) / TLFS_STATE_PAGE);
    uint8_t *page = parent_map(parent, NO_RAM(step ? 1 : 0), ACCESS_READ | ACCESS_WRITE);
    PARENT_EQ(page != NULL, 1);
    if (!step) {
        const uint64_t input[] = {parent->data->shared[1], 0, 1};
        memcpy(page, input, sizeof(input));
    }
    (void)vp;
    return TEST_PASS;
}

TLFS_GUEST(TL0727)
{
    ENABLE_HYPERCALLS();
    SHARED[1] = read_cr3();
    /* The parent provides the input page during the call. */
    CHECK_LOCAL_REMAP(hypercall(CALL_FLUSH_SPACE, NO_RAM(0), 0));
    CHECK_EQ(SHARED[0], 1);
    register_input(vp);
    register_name(vp, 0, REG_LSTAR);
    wrmsr(MSR_LSTAR, 0x1000);
    CHECK_EQ(STATUS(hypercall(CALL_GET_REGISTERS | CALL_REPS(1), INPUT(vp), NO_RAM(1))), 0);
    CHECK_EQ(SHARED[0], 2);
    CHECK_EQ(load(NO_RAM(1)), 0x1000);
    PARENT_CALL(0);
    wrmsr(MSR_LSTAR, 0x2000);
    CHECK_EQ(STATUS(hypercall(CALL_GET_REGISTERS | CALL_REPS(1), INPUT(vp), NO_RAM(1))), 0);
    CHECK_EQ(SHARED[0], 3);
    CHECK_EQ(load(NO_RAM(1)), 0x2000);
}

TLFS_PROGRAM_TEST(TL0727, .privileges = TLFS_HV_ACCESS_HYPERCALL, .hypercalls = TLFS_CALL_FLUSH,
                  .call_privileges = TLFS_ACCESS_VP_REGISTERS, .message = message, .call = call)

REGISTER_TLFS_TEST(TL0727, test,
                   "Hypercall input and output without access send memory intercepts",
                   TLFS_SPEC_V6_0B, "3.6");
