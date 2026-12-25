/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 10.2.3 accesses the task priority, which 64 bit guests reach through CR8. */
#include "tlfs/program.h"

TLFS_GUEST(TL0267)
{
    uint64_t cr8;
    apic_enable();
    wrmsr(MSR_TPR, 0x50);
    __asm__ volatile ("mov %%cr8, %0" : "=r"(cr8));
    CHECK_EQ(cr8, 5);
    __asm__ volatile ("mov %0, %%cr8" :: "r"(UINT64_C(9)));
    CHECK_EQ(rdmsr(MSR_TPR), 0x90);
    __asm__ volatile ("mov %0, %%cr8" :: "r"(UINT64_C(0)));
}

TLFS_PROGRAM_TEST(TL0267, .privileges = TLFS_ACCESS_APIC)

REGISTER_TLFS_TEST(TL0267, test, "TPR MSR and CR8 show the same priority",
                   TLFS_SPEC_V6_0B, "10.2.3");
