/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 4.2.2 requires a privilege flag for each group of hypercalls. */
#include "tlfs/program.h"

TLFS_GUEST(TL0589)
{
    enum { CALL_PROCESSOR_RUNTIME = 0x0004, CALL_PARKED_PROCESSORS = 0x0009 };
    ENABLE_HYPERCALLS();
    store(INPUT(vp), PARTITION_SELF);
    CHECK_NE(STATUS(hypercall(CALL_PROCESSOR_RUNTIME, INPUT(vp), OUTPUT(vp))), 0);
    CHECK_NE(STATUS(hypercall(CALL_PARKED_PROCESSORS, INPUT(vp), OUTPUT(vp))), 0);
}

TLFS_PROGRAM_TEST(TL0589, .privileges = TLFS_HV_ACCESS_HYPERCALL,
                  .withheld_calls = TLFS_ACCESS_CPU_MANAGEMENT)

REGISTER_TLFS_TEST(TL0589, test,
                   "Processor management calls fail without CpuManagement",
                   TLFS_SPEC_V6_0B, "4.2.2");
