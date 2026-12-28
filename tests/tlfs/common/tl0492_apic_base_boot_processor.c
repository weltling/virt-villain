/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 7.6 lets a VP find out whether it is the boot processor. */
#include "tlfs/program.h"

TLFS_GUEST(TL0492)
{
    enum { MSR_APIC_BASE = 0x1b, BOOT_PROCESSOR = 0x100, APIC_ENABLED = 0x800 };
    uint64_t base = rdmsr(MSR_APIC_BASE);
    CHECK_EQ(base & BOOT_PROCESSOR, vp ? 0 : BOOT_PROCESSOR);
    CHECK_EQ(base & APIC_ENABLED, APIC_ENABLED);
    CHECK_EQ(base & 0xfffff000, TLFS_PROGRAM_APIC);
}

TLFS_PROGRAM_TEST(TL0492, .vps = 2, .lapic = true)

REGISTER_TLFS_TEST(TL0492, test,
                   "APIC base MSR marks only VP0 as boot processor",
                   TLFS_SPEC_V6_0B, "7.6");
