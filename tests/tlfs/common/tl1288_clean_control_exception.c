/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 16.5 lets the hypervisor cache the fields whose clean bit is set. */
#include "tlfs/nested.h"

TLFS_NESTED(TL1288)
{
    NESTED_CALL(1);
    __asm__ volatile ("ud2");
}

TLFS_GUEST(TL1288)
{
    SETUP_NESTED(TL1288);
    EXPECT_CALL(vmcs, 1);
    /* The bit of the changed group must be clear, all others can stay set. */
    state->clean = CLEAN_ALL & ~CLEAN_CONTROL_EXCPN;
    vmcs->exception_bitmap = 1 << VECTOR_UD;
    EXPECT_EXIT(vmcs, EXIT_EXCEPTION);
    CHECK_EQ(vmcs->exit_interruption & 0xff, VECTOR_UD);
}

TLFS_PROGRAM_TEST(TL1288, .nested = true, .privileges = TLFS_ACCESS_APIC)

REGISTER_TLFS_TEST(TL1288, test,
                   "Cleared CONTROL_EXCPN bit reloads the group",
                   TLFS_SPEC_V6_0B, "16.5");
