/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 8.5 raises #UD for MONITOR and MWAIT when CPUID does not advertise them. */
#include "tlfs/program.h"

TLFS_GUEST(TL0321)
{
    uint32_t regs[4];
    cpuid(TLFS_HV_CPUID_FEATURES, regs);
    /* EDX bit 0 reports MWAIT support. */
    if (regs[3] & 1)
        UNSUPPORTED();
    state->fault = 0;
    TRY("monitor", :: "a"(PAGE(0)), "c"(0), "d"(0), TRY_INPUT : "r11", "memory", "cc");
    CHECK_FAULT(state->fault, VECTOR_UD);
    state->fault = 0;
    TRY("mwait", :: "a"(0), "c"(0), TRY_INPUT : "r11", "memory", "cc");
    CHECK_FAULT(state->fault, VECTOR_UD);
}

TLFS_PROGRAM_TEST(TL0321)

REGISTER_TLFS_TEST(TL0321, test, "MONITOR and MWAIT raise #UD when MWAIT is not advertised",
                   TLFS_SPEC_V6_0B, "8.5");
