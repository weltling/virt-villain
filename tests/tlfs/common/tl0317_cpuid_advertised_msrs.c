/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 2.4 indicates the features that are available to the partition. */
#include "tlfs/program.h"

#define CHECK_READABLE(bit, msr) do { \
    if (features[0] & 1U << (bit)) \
        CHECK_FAULT(try_rdmsr(state, (msr), &value), 0); \
} while (0)

TLFS_GUEST(TL0317)
{
    uint32_t features[4];
    uint64_t value;
    cpuid(TLFS_HV_CPUID_FEATURES, features);
    CHECK_READABLE(0, MSR_VP_RUNTIME);
    CHECK_READABLE(1, MSR_CLOCK);
    CHECK_READABLE(2, MSR_SCONTROL);
    CHECK_READABLE(2, MSR_SVERSION);
    CHECK_READABLE(2, MSR_SIEFP);
    CHECK_READABLE(2, MSR_SIMP);
    CHECK_READABLE(2, MSR_SINT(15));
    CHECK_READABLE(3, MSR_TIMER_CONFIG(3));
    CHECK_READABLE(3, MSR_TIMER_COUNT(3));
    CHECK_READABLE(4, MSR_ICR);
    CHECK_READABLE(4, MSR_TPR);
    CHECK_READABLE(5, MSR_GUEST_OS_ID);
    CHECK_READABLE(5, MSR_HYPERCALL);
    CHECK_READABLE(6, MSR_VP_INDEX);
    CHECK_READABLE(9, MSR_TSC_PAGE);
    CHECK_READABLE(11, MSR_TSC_FREQUENCY);
    CHECK_READABLE(11, MSR_APIC_FREQUENCY);
}

TLFS_PROGRAM_TEST(TL0317,
                  .privileges = TLFS_ACCESS_VP_RUNTIME | SYNIC_TIMERS | TLFS_ACCESS_APIC |
                                TLFS_HV_ACCESS_HYPERCALL | TLFS_HV_ACCESS_VP_INDEX |
                                TLFS_ACCESS_TSC_PAGE)

REGISTER_TLFS_TEST(TL0317, test,
                   "Every MSR group advertised in leaf 0x40000003 can be read without #GP",
                   TLFS_SPEC_V6_0B, "2.4");
