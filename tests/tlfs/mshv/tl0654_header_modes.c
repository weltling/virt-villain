/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 13.2 defines the header of the intercept messages. */
#include "tlfs/parent.h"

enum { PORT = 0x90 };

static test_result_t prepare(struct tlfs_parent *parent)
{
    PARENT_EQ(parent_intercept(parent, INTERCEPT_IO_PORT, ACCESS_READ | ACCESS_WRITE, PORT), 0);
    return TEST_PASS;
}

static struct parent_state saved;

/* The VP continues in another mode at PAGE(0). The message brings it back. */
static test_result_t call(struct tlfs_parent *parent, unsigned vp, unsigned code)
{
    PARENT_TRY(parent_save(parent, vp, &saved));
    /* An I/O permission bitmap in zeroed RAM permits the port in virtual 8086 mode. */
    union hv_register_value tss = {.segment = {
        .base = PAGE(1), .limit = 0xfff, .selector = 0x18, .attributes = 0x8b,
    }};
    PARENT_TRY(parent_set_value(parent, vp, MSHV_TR, tss));
    return parent_enter(parent, vp, code, 0, PAGE(0));
}

static test_result_t message(struct tlfs_parent *parent, unsigned vp,
                             const struct parent_message *message)
{
    static const struct {
        uint16_t state, selector;
        uint64_t base;
    } expected[] = {
        [MODE_REAL] = {0, PAGE(0) >> 4, PAGE(0)},
        [MODE_V86] = {STATE_CPL | STATE_CR0_PE, PAGE(0) >> 4, PAGE(0)},
        [MODE_PROTECTED] = {STATE_CR0_PE, 0x08, 0},
    };
    unsigned mode = (unsigned)parent->data->shared[0]++;
    PARENT_EQ(message->type, MESSAGE_IO_PORT);
    PARENT_EQ(message->header.execution_state & (STATE_CPL | STATE_CR0_PE | STATE_EFER_LMA),
              expected[mode].state);
    PARENT_EQ(message->header.cs.selector, expected[mode].selector);
    PARENT_EQ(message->header.cs.base, expected[mode].base);
    PARENT_EQ(message->header.rip, PAGE(0) - expected[mode].base);
    return parent_restore(parent, vp, &saved);
}

TLFS_GUEST(TL0654)
{
    /* OUT with AL to the port. */
    store32(PAGE(0), 0x90e6);
    for (unsigned mode = 0; mode < 3; ++mode)
        PARENT_CALL(mode);
    CHECK_EQ(SHARED[0], 3);
}

TLFS_PROGRAM_TEST(TL0654, .message = message, .call = call, .prepare = prepare)

REGISTER_TLFS_TEST(TL0654, test,
                   "Header describes real, virtual 8086 and protected mode",
                   TLFS_SPEC_V6_0B, "13.2");
