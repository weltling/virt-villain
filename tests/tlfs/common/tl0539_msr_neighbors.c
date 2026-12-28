/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b appendix C lists every synthetic MSR. The numbers next to them are unassigned. */
#include "tlfs/program.h"

TLFS_GUEST(TL0539)
{
    uint64_t value;
#define CHECK_UNASSIGNED(msr) do { \
    CHECK_GP(try_rdmsr(state, (msr), &value)); \
    CHECK_GP(try_wrmsr(state, (msr), 0)); \
} while (0)
    CHECK_UNASSIGNED(0x40000004);
    CHECK_UNASSIGNED(0x4000000f);
    CHECK_UNASSIGNED(0x40000011);
    CHECK_UNASSIGNED(0x4000001f);
    CHECK_UNASSIGNED(0x40000024);
    CHECK_UNASSIGNED(0x4000003f);
    CHECK_UNASSIGNED(0x40000041);
    CHECK_UNASSIGNED(0x4000006f);
    CHECK_UNASSIGNED(0x4000007f);
    CHECK_UNASSIGNED(0x40000085);
    CHECK_UNASSIGNED(0x4000008f);
    CHECK_UNASSIGNED(0x400000a0);
    CHECK_UNASSIGNED(0x400000af);
    CHECK_UNASSIGNED(0x400000b8);
    CHECK_UNASSIGNED(0x400000ef);
}

TLFS_PROGRAM_TEST(TL0539)

REGISTER_TLFS_TEST(TL0539, test,
                   "MSR numbers next to each synthetic range raise #GP",
                   TLFS_SPEC_V6_0B, "App. C");
