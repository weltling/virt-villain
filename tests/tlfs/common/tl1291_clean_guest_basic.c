/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 16.5 lets the hypervisor cache the fields whose clean bit is set. */
#include "tlfs/nested.h"

TLFS_NESTED(TL1291)
{
    uint64_t flags;
    NESTED_CALL(1);
    __asm__ volatile ("lea -128(%%rsp), %%rsp; pushfq; pop %0; lea 128(%%rsp), %%rsp"
                      : "=r"(flags));
    NESTED_CALL(flags & 0x200000);
}

TLFS_GUEST(TL1291)
{
    SETUP_NESTED(TL1291);
    EXPECT_CALL(vmcs, 1);
    /* The bit of the changed group must be clear, all others can stay set. */
    state->clean = CLEAN_ALL & ~CLEAN_GUEST_BASIC;
    vmcs->guest_rflags |= 0x200000;
    EXPECT_CALL(vmcs, 0x200000);
}

TLFS_PROGRAM_TEST(TL1291, .nested = true, .privileges = TLFS_ACCESS_APIC)

REGISTER_TLFS_TEST(TL1291, test,
                   "Cleared GUEST_BASIC bit reloads the group",
                   TLFS_SPEC_V6_0B, "16.5");
