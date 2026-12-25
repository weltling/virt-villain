/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 2.4 defines leaves that describe the partition and the hypervisor, not a VP. */
#include "tlfs/program.h"

TLFS_GUEST(TL0318)
{
    uint32_t regs[4];
    if (vp == 0)
        wrmsr(MSR_GUEST_OS_ID, OS_ID);
    SYNC();
    cpuid(0x40000000, regs);
    uint32_t leaves = regs[0] - 0x40000000 + 1;
    CHECK_LE(leaves, 256);
    for (uint32_t leaf = 0; leaf < leaves; ++leaf) {
        cpuid(0x40000000 + leaf, regs);
        for (unsigned i = 0; i < 4; ++i)
            store32(PAGE(vp) + 16 * leaf + 4 * i, regs[i]);
    }
    SYNC();
    for (uint32_t i = 0; i < 16 * leaves; i += 4)
        CHECK_EQ(load32(PAGE(vp) + i), load32(PAGE(!vp) + i));
}

TLFS_PROGRAM_TEST(TL0318, .vps = 2, .privileges = TLFS_HV_ACCESS_HYPERCALL)

REGISTER_TLFS_TEST(TL0318, test, "Hypervisor leaves are identical on both VPs",
                   TLFS_SPEC_V6_0B, "2.4");
