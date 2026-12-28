/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 7.8 lets the parent read and write the registers of a virtual processor. */
#include "tlfs/parent.h"

static test_result_t call(struct tlfs_parent *parent, unsigned vp, unsigned code)
{
    (void)code;
    PARENT_TRY(parent_expect(parent, vp, REG_APIC_BASE, parent->data->shared[0]));
    return parent_expect(parent, vp, REG_DEBUG_CTL, parent->data->shared[1]);
}

TLFS_GUEST(TL0784)
{
    enum { MSR_APIC_BASE = 0x1b, MSR_DEBUG_CTL = 0x1d9 };
    SHARED[0] = rdmsr(MSR_APIC_BASE);
    SHARED[1] = rdmsr(MSR_DEBUG_CTL);
    PARENT_CALL(0);
}

TLFS_PROGRAM_TEST(TL0784, .call = call)

REGISTER_TLFS_TEST(TL0784, test,
                   "APIC base and debug control registers match their MSRs",
                   TLFS_SPEC_V6_0B, "7.8");
