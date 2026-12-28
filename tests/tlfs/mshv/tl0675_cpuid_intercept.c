/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 8.11 describes how the parent intercepts CPUID. */
#include "tlfs/parent.h"

enum { LEAF = 0x80000002 };

static test_result_t call(struct tlfs_parent *parent, unsigned vp, unsigned code)
{
    (void)vp;
    (void)code;
    PARENT_EQ(parent_intercept(parent, INTERCEPT_CPUID, ACCESS_EXECUTE, LEAF), 0);
    return TEST_PASS;
}

static test_result_t message(struct tlfs_parent *parent, unsigned vp,
                             const struct parent_message *message)
{
    volatile uint64_t *shared = parent->data->shared;
    PARENT_EQ(message->type, MESSAGE_CPUID);
    PARENT_EQ(message->cpuid.rax, LEAF);
    PARENT_EQ(message->cpuid.default_rax, shared[0]);
    PARENT_EQ(message->cpuid.default_rbx, shared[1]);
    PARENT_EQ(message->cpuid.default_rcx, shared[2]);
    PARENT_EQ(message->cpuid.default_rdx, shared[3]);
    PARENT_TRY(parent_set(parent, vp, MSHV_RAX, (uint32_t)~message->cpuid.default_rax));
    PARENT_TRY(parent_set(parent, vp, MSHV_RBX, (uint32_t)~message->cpuid.default_rbx));
    PARENT_TRY(parent_set(parent, vp, MSHV_RCX, (uint32_t)~message->cpuid.default_rcx));
    PARENT_TRY(parent_set(parent, vp, MSHV_RDX, (uint32_t)~message->cpuid.default_rdx));
    ++shared[4];
    return parent_skip(parent, vp, message);
}

TLFS_GUEST(TL0675)
{
    uint32_t before[4], after[4];
    cpuid(LEAF, before);
    for (unsigned i = 0; i < 4; ++i)
        SHARED[i] = before[i];
    PARENT_CALL(0);
    cpuid(LEAF, after);
    CHECK_EQ(SHARED[4], 1);
    for (unsigned i = 0; i < 4; ++i)
        CHECK_EQ(after[i], ~before[i]);
    /* Other leaves stay with the hypervisor. */
    cpuid(LEAF + 1, after);
    cpuid(0, after);
    CHECK_EQ(SHARED[4], 1);
}

TLFS_PROGRAM_TEST(TL0675, .message = message, .call = call)

REGISTER_TLFS_TEST(TL0675, test,
                   "CPUID intercept covers one leaf and offers the default result",
                   TLFS_SPEC_V6_0B, "8.11");
