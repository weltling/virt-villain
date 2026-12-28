/* SPDX-License-Identifier: Apache-2.0 */
/*
 * TLFS 6.0b section 7.10 returns descriptor tables and segments in the documented register
 * formats.
 */
#include "tlfs/program.h"

TLFS_GUEST(TL0301)
{
    ENABLE_HYPERCALLS();
    register_input(vp);
    register_name(vp, 0, REG_GDTR);
    register_name(vp, 1, REG_IDTR);
    register_name(vp, 2, REG_CS);
    register_name(vp, 3, REG_SS);
    uint64_t result = get_registers(vp, 4);
    NEED_CALL(result);
    CHECK_EQ(STATUS(result), 0);
    CHECK_EQ(REPS(result), 4);
    /* A table register holds the limit in bits 63 to 48 and the base in the high half. */
    CHECK_EQ(load(OUTPUT(vp)) >> 48, 87);
    CHECK_EQ(load(OUTPUT(vp) + 8), TLFS_STATE_GDT);
    CHECK_EQ(load(OUTPUT(vp) + 16) >> 48, 0xfff);
    CHECK_EQ(load(OUTPUT(vp) + 24), TLFS_STATE_IDT);
    /* A segment register holds the selector in bits 47 to 32 of the high half. */
    CHECK_EQ(load(OUTPUT(vp) + 40) >> 32 & 0xffff, 0x08);
    CHECK_EQ(load(OUTPUT(vp) + 56) >> 32 & 0xffff, 0x10);
}

TLFS_PROGRAM_TEST(TL0301, .privileges = TLFS_HV_ACCESS_HYPERCALL,
                  .call_privileges = TLFS_ACCESS_VP_REGISTERS)

REGISTER_TLFS_TEST(TL0301, test, "HvGetVpRegisters matches descriptor tables and selectors",
                   TLFS_SPEC_V6_0B, "7.10");
