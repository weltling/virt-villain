/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 7.10 starts a VP with the given control register state. */
#include "tlfs/program.h"

TLFS_GUEST(TL0290)
{
    if (vp == 0) {
        ENABLE_HYPERCALLS();
        start_input(vp);
        store(INPUT(vp) + START_CR3, build_space(8));
        store(INPUT(vp) + START_PAT, UINT64_C(0x0007010600070406));
        CHECK_EQ(STATUS(start_vp1(vp)), 0);
    } else {
        uint64_t cr0;
        __asm__ volatile ("mov %%cr0, %0" : "=r"(cr0));
        CHECK_EQ(cr0, 0x80010033);
        CHECK_EQ(read_cr3(), PAGE(8));
        CHECK_EQ(read_cr4(), load(INPUT(0) + START_CR4));
        CHECK_EQ(rdmsr(MSR_EFER), 0xd00);
        CHECK_EQ(rdmsr(MSR_PAT), UINT64_C(0x0007010600070406));
    }
    SYNC();
}

TLFS_PROGRAM_TEST(TL0290, .vps = 2, .privileges = TLFS_HV_ACCESS_HYPERCALL,
                  .call_privileges = TLFS_ACCESS_START_VP, .startup = true)

REGISTER_TLFS_TEST(TL0290, test, "Started VP has the given CR0, CR3, CR4, EFER and PAT values",
                   TLFS_SPEC_V6_0B, "7.10");
