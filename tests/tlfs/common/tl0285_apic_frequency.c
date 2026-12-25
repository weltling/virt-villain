/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b appendix C reports the frequency of the local APIC in Hz. */
#include "tlfs/program.h"

TLFS_GUEST(TL0285)
{
    enum { APIC_INITIAL_COUNT = 0x380, APIC_CURRENT_COUNT = 0x390, APIC_DIVIDE = 0x3e0 };
    enum { APIC_LVT_TIMER = 0x320, LVT_MASKED = 1 << 16, DIVIDE_BY_1 = 0xb };
    apic_enable();
    apic_write(APIC_DIVIDE, DIVIDE_BY_1);
    apic_write(APIC_LVT_TIMER, LVT_MASKED | VECTOR_A);
    apic_write(APIC_INITIAL_COUNT, UINT32_MAX);
    uint32_t count = apic_read(APIC_CURRENT_COUNT);
    uint64_t start = rdmsr(MSR_CLOCK);
    WAIT_CLOCK(start + 100 * MS);
    uint64_t cycles = count - apic_read(APIC_CURRENT_COUNT), time = rdmsr(MSR_CLOCK) - start;
    uint64_t expected = rdmsr(MSR_APIC_FREQUENCY) / 1000 * time / 10000;
    /* Allow one percent for the time between the reads. */
    CHECK_GE(cycles, expected - expected / 100);
    CHECK_LE(cycles, expected + expected / 100);
}

TLFS_PROGRAM_TEST(TL0285, .privileges = TLFS_ACCESS_CLOCK | TLFS_ACCESS_FREQUENCY,
                  .features = TLFS_FEATURE_FREQUENCY)

REGISTER_TLFS_TEST(TL0285, test,
                   "APIC frequency MSR matches the APIC timer rate against the reference counter",
                   TLFS_SPEC_V6_0B, "App. C");
