/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 4.2.2 lets the parent withhold every privilege. */
#include "tlfs/program.h"

TLFS_GUEST(TL0550)
{
    uint32_t regs[4];
    uint64_t value;
    cpuid(TLFS_HV_CPUID_INTERFACE, regs);
    CHECK_EQ(regs[0], TLFS_HV_INTERFACE);
    CHECK_GP(try_rdmsr(state, MSR_GUEST_OS_ID, &value));
    CHECK_GP(try_rdmsr(state, MSR_HYPERCALL, &value));
    CHECK_GP(try_rdmsr(state, MSR_VP_INDEX, &value));
    CHECK_GP(try_rdmsr(state, MSR_RESET, &value));
    CHECK_GP(try_rdmsr(state, MSR_VP_RUNTIME, &value));
    CHECK_GP(try_rdmsr(state, MSR_CLOCK, &value));
    CHECK_GP(try_rdmsr(state, MSR_TSC_PAGE, &value));
    CHECK_GP(try_rdmsr(state, MSR_TSC_FREQUENCY, &value));
    CHECK_GP(try_rdmsr(state, MSR_ICR, &value));
    CHECK_GP(try_rdmsr(state, MSR_SCONTROL, &value));
    CHECK_GP(try_rdmsr(state, MSR_TIMER_CONFIG(0), &value));
    CHECK_GP(try_rdmsr(state, MSR_GUEST_IDLE, &value));
}

TLFS_PROGRAM_TEST(TL0550,
                  .withheld = TLFS_ACCESS_VP_RUNTIME | TLFS_ACCESS_CLOCK | TLFS_ACCESS_SYNIC |
                              TLFS_ACCESS_TIMER | TLFS_ACCESS_APIC | TLFS_HV_ACCESS_HYPERCALL |
                              TLFS_HV_ACCESS_VP_INDEX | TLFS_ACCESS_RESET | TLFS_ACCESS_TSC_PAGE |
                              TLFS_ACCESS_GUEST_IDLE | TLFS_ACCESS_FREQUENCY)

REGISTER_TLFS_TEST(TL0550, test,
                   "Partition without privileges keeps its interface leaf and no MSRs",
                   TLFS_SPEC_V6_0B, "4.2.2");
