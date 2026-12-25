/* SPDX-License-Identifier: Apache-2.0 */
/*
 * TLFS 6.0b section 8.10 gives #GP for an MSR without its privilege when the parent installs no
 * intercept.
 */
#include "tlfs/program.h"

TLFS_GUEST(TL0132)
{
    uint64_t value;
    CHECK_GP(try_rdmsr(state, MSR_TSC_FREQUENCY, &value));
    CHECK_GP(try_rdmsr(state, MSR_APIC_FREQUENCY, &value));
}

TLFS_PROGRAM_TEST(TL0132, .withheld = TLFS_ACCESS_FREQUENCY)

REGISTER_TLFS_TEST(TL0132, test, "Frequency MSR reads raise #GP without AccessFrequencyRegs",
                   TLFS_SPEC_V6_0B, "8.10");
