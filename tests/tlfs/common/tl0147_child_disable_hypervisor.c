/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b appendix A restricts this call to the root partition. */
#include "tlfs/program.h"

TLFS_GUEST(TL0147)
{
    enum { CALL_DISABLE_HYPERVISOR = 0x008f, CALL_UNASSIGNED = 0x0005 };
    ENABLE_HYPERCALLS();
    CHECK_NE(STATUS(hypercall(CALL_DISABLE_HYPERVISOR, INPUT(vp), 0)), 0);
    CHECK_EQ(STATUS(hypercall(CALL_UNASSIGNED, 0, 0)), INVALID_CODE);
}

TLFS_PROGRAM_TEST(TL0147, .privileges = TLFS_HV_ACCESS_HYPERCALL)

REGISTER_TLFS_TEST(TL0147, test, "HvCallDisableHypervisor fails and later hypercalls still work",
                   TLFS_SPEC_V6_0B, "App. A");
