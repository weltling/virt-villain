/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 10.5 allows vectors from 0x10 to 0xFF. */
#include "tlfs/program.h"

TLFS_GUEST(TL0253)
{
    ENABLE_HYPERCALLS();
    apic_enable();
    /* The interrupts stay pending because both vectors have no regular handler. */
    CHECK_EQ(STATUS(cluster_ipi(0x10, 1)), 0);
    CHECK_EQ(STATUS(cluster_ipi(0xff, 1)), 0);
    WAIT(apic_pending(0x10) && apic_pending(0xff));
}

TLFS_PROGRAM_TEST(TL0253, .privileges = TLFS_HV_ACCESS_HYPERCALL,
                  .hypercalls = TLFS_CALL_CLUSTER_IPI)

REGISTER_TLFS_TEST(TL0253, test, "Vectors 0x10 and 0xFF are accepted",
                   TLFS_SPEC_V6_0B, "10.5");
