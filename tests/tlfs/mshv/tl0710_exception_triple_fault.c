/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 11.10 reports a triple fault as an unrecoverable exception. */
#include "tlfs/parent.h"

enum { REPORTED = 0x100 };

static test_result_t fault_result(struct tlfs_parent *parent, unsigned vp, uint32_t fault)
{
    struct tlfs_state *state = &parent->data->vp[vp];
    uint64_t resume = state->resume;
    state->fault = fault;
    state->resume = 0;
    return parent_set(parent, vp, MSHV_RIP, resume);
}

static test_result_t message(struct tlfs_parent *parent, unsigned vp,
                             const struct parent_message *message)
{
    union hv_register_value idt = {.table = {.limit = 0xfff, .base = TLFS_STATE_IDT}};
    PARENT_EQ(message->type, MESSAGE_UNRECOVERABLE);
    PARENT_TRY(parent_set_value(parent, vp, MSHV_IDTR, idt));
    PARENT_TRY(parent_set(parent, vp, REG_PENDING_INTERRUPTION, 0));
    return fault_result(parent, vp, REPORTED);
}

TLFS_GUEST(TL0710)
{
    struct { uint16_t limit; uint64_t base; } __attribute__((packed)) idt, empty;
    __asm__ volatile ("sidt %0" : "=m"(idt));
    empty.limit = 0;
    empty.base = idt.base;
    state->fault = 0;
    TRY("lidt %[empty]; ud2", :: [empty] "m"(empty), TRY_INPUT : "r11", "memory", "cc");
    CHECK_EQ(state->fault, REPORTED);
    /* The parent restored the table. */
    TRY("ud2", :: TRY_INPUT : "r11", "memory", "cc");
    CHECK_FAULT(state->fault, VECTOR_UD);
}

TLFS_PROGRAM_TEST(TL0710, .message = message)

REGISTER_TLFS_TEST(TL0710, test,
                   "Triple fault reports an unrecoverable exception",
                   TLFS_SPEC_V6_0B, "11.10");
