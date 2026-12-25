/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 4.3 passes the address and the size of a crash message in P3 and P4. */
#include "tlfs/program.h"

TLFS_GUEST(TL0324)
{
    enum { LENGTH = 64 };
    const uint64_t message = UINT64_C(1) << 62, notify = UINT64_C(1) << 63;
    /* Reading the control MSR returns the supported actions. */
    if (!(rdmsr(MSR_CRASH_CTL) & message))
        UNSUPPORTED();
    for (unsigned i = 0; i < 3; ++i)
        wrmsr(MSR_CRASH(i), MARK(i));
    wrmsr(MSR_CRASH(3), PAGE(0));
    wrmsr(MSR_CRASH(4), LENGTH);
    wrmsr(MSR_CRASH_CTL, message | notify);
    CHECK_EQ(state->crash_notifications, 1);
    CHECK_EQ(state->crash[3], PAGE(0));
    CHECK_EQ(state->crash[4], LENGTH);
}

TLFS_PROGRAM_TEST(TL0324, .features = TLFS_FEATURE_CRASH_MSRS)

REGISTER_TLFS_TEST(TL0324, test, "CrashMessage passes the message address and length to the parent",
                   TLFS_SPEC_V6_0B, "4.3");
