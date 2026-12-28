/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 8.13 describes how the parent intercepts exceptions. */
#include "tlfs/parent.h"

enum { REPORTED = 0x100 };

static test_result_t prepare(struct tlfs_parent *parent)
{
    static const uint8_t vectors[] = {0, 1, 6, 7, 11, 12, 13, 14, 16, 17, 19};
    for (unsigned i = 0; i < sizeof(vectors); ++i)
        PARENT_EQ(parent_intercept(parent, INTERCEPT_EXCEPTION, ACCESS_EXECUTE, vectors[i]), 0);
    return TEST_PASS;
}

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
    PARENT_EQ(message->type, MESSAGE_EXCEPTION);
    /* These exceptions push an error code. */
    const uint32_t codes = 1 << 11 | 1 << 12 | 1 << 13 | 1 << 14 | 1 << 17;
    uint32_t vector = (uint32_t)parent->data->shared[0];
    PARENT_EQ(message->exception.vector, vector);
    PARENT_EQ(message->exception.error_code_valid & 1, codes >> vector & 1);
    if (vector == 1)
        PARENT_TRY(parent_set(parent, vp, MSHV_RFLAGS, message->header.rflags & ~UINT64_C(0x100)));
    ++parent->data->shared[1];
    return fault_result(parent, vp, REPORTED + vector);
}

TLFS_GUEST(TL0684)
{
    /* The parent reports the exception and continues behind the instruction. */
#define EXPECT_EXCEPTION(vector, instruction, ...) do { \
        state->fault = 0; \
        SHARED[0] = (vector); \
        TRY(instruction, __VA_ARGS__); \
        CHECK_EQ(state->fault, REPORTED + (vector)); \
    } while (0)
        enum { USER_DATA_ENTRY = TLFS_STATE_GDT + 0x30, AC = 1 << 18, AM = 1 << 18, TS = 1 << 3 };
        uint64_t cr0, entry = load(USER_DATA_ENTRY);
        uint32_t mxcsr = 0x1f80 & ~0x80U;
        uint16_t fpu = 0x37b;
        __asm__ volatile ("mov %%cr0, %0" : "=r"(cr0));
        EXPECT_EXCEPTION(0, "xor %%edx, %%edx; div %0", :: "r"(0), "a"(1), TRY_INPUT
                         : "r11", "rdx", "memory", "cc");
        EXPECT_EXCEPTION(1, "lea -128(%%rsp), %%rsp; pushfq; orq $0x100, (%%rsp); popfq;"
                         "lea 128(%%rsp), %%rsp; nop", :: TRY_INPUT : "r11", "memory", "cc");
        EXPECT_EXCEPTION(6, "ud2", :: TRY_INPUT : "r11", "memory", "cc");
        __asm__ volatile ("mov %0, %%cr0" :: "r"(cr0 | TS));
        EXPECT_EXCEPTION(7, "fninit", :: TRY_INPUT : "r11", "memory", "cc");
        __asm__ volatile ("mov %0, %%cr0" :: "r"(cr0));
        /* A segment that is not present. */
        store(USER_DATA_ENTRY, entry & ~(UINT64_C(1) << 47));
        EXPECT_EXCEPTION(11, "mov %w0, %%es", :: "r"(0x30), TRY_INPUT : "r11", "memory", "cc");
        store(USER_DATA_ENTRY, entry);
        EXPECT_EXCEPTION(12, "mov %%ss:(%%rsp, %0), %0", :: "r"(UINT64_C(1) << 62), TRY_INPUT
                         : "r11", "memory", "cc");
        EXPECT_EXCEPTION(13, "mov (%0), %0", :: "r"(UINT64_C(1) << 62), TRY_INPUT
                         : "r11", "memory", "cc");
        EXPECT_EXCEPTION(14, "mov (%0), %0", :: "r"(WINDOW(5)), TRY_INPUT : "r11", "memory", "cc");
        EXPECT_EXCEPTION(16, "fninit; fldcw %0; fld1; fldz; fdivrp; fwait", :: "m"(fpu), TRY_INPUT
                         : "r11", "memory", "cc");
        __asm__ volatile ("fninit");
        EXPECT_EXCEPTION(19, "ldmxcsr %0; xorps %%xmm0, %%xmm0; divss %%xmm0, %%xmm0",
                         :: "m"(mxcsr), TRY_INPUT : "r11", "memory", "cc");
        /* An alignment check needs user mode. */
        __asm__ volatile ("mov %0, %%cr0" :: "r"(cr0 | AM));
        SHARED[0] = 17;
        CHECK_EQ(TRY_USER_FLAGS(state, 2 | AC, "mov (%%rax), %%eax", PAGE(0) + 1), REPORTED + 17);
        __asm__ volatile ("mov %0, %%cr0" :: "r"(cr0));
        CHECK_EQ(SHARED[1], 11);
}

TLFS_PROGRAM_TEST(TL0684, .user = true, .message = message, .prepare = prepare)

REGISTER_TLFS_TEST(TL0684, test,
                   "Exceptions report their vector and whether an error code is valid",
                   TLFS_SPEC_V6_0B, "8.13");
