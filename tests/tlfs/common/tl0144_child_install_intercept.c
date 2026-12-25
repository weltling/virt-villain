/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b appendix A restricts this call to the parent or root partition. */
#include "tlfs/program.h"

TLFS_GUEST(TL0144)
{
    enum { CALL_INSTALL_INTERCEPT = 0x004d, ACCESS_EXECUTE = 4, INTERCEPT_CPUID = 2 };
    uint32_t regs[4];
    ENABLE_HYPERCALLS();
    store(INPUT(vp), PARTITION_SELF);
    store(INPUT(vp) + 8, ACCESS_EXECUTE | (uint64_t)INTERCEPT_CPUID << 32);
    store(INPUT(vp) + 16, TLFS_HV_CPUID_INTERFACE);
    CHECK_NE(STATUS(hypercall(CALL_INSTALL_INTERCEPT, INPUT(vp), 0)), 0);
    cpuid(TLFS_HV_CPUID_INTERFACE, regs);
    CHECK_EQ(regs[0], TLFS_HV_INTERFACE);
}

TLFS_PROGRAM_TEST(TL0144, .privileges = TLFS_HV_ACCESS_HYPERCALL)

REGISTER_TLFS_TEST(TL0144, test,
                   "HvInstallIntercept fails and the intercepted instruction still works",
                   TLFS_SPEC_V6_0B, "App. A");
