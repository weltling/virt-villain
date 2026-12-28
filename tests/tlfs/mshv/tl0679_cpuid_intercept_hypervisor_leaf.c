/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 8.11 describes how the parent intercepts CPUID. */
#include "tlfs/parent.h"

static test_result_t prepare(struct tlfs_parent *parent)
{
    PARENT_EQ(parent_intercept(parent, INTERCEPT_CPUID, ACCESS_EXECUTE, 0x40000001), 0);
    return TEST_PASS;
}

static test_result_t message(struct tlfs_parent *parent, unsigned vp,
                             const struct parent_message *message)
{
    PARENT_EQ(message->type, MESSAGE_CPUID);
    PARENT_EQ(message->cpuid.rax, 0x40000001);
    PARENT_EQ(message->cpuid.rcx, 3);
    PARENT_EQ(message->cpuid.default_rax, TLFS_HV_INTERFACE);
    PARENT_TRY(parent_set(parent, vp, MSHV_RAX, 0x1234));
    return parent_skip(parent, vp, message);
}

TLFS_GUEST(TL0679)
{
    uint32_t eax = 0x40000001, ecx = 3;
    __asm__ volatile ("cpuid" : "+a"(eax), "+c"(ecx) :: "rbx", "rdx");
    CHECK_EQ(eax, 0x1234);
}

TLFS_PROGRAM_TEST(TL0679, .message = message, .prepare = prepare)

REGISTER_TLFS_TEST(TL0679, test,
                   "CPUID intercept of a hypervisor leaf reports the subleaf",
                   TLFS_SPEC_V6_0B, "8.11");
