/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 3.7.1 rejects a variable header for hypercalls that do not document one. */
#include "tlfs/program.h"

TLFS_GUEST(TL0410)
{
    ENABLE_HYPERCALLS();
    flush_input(vp, read_cr3(), 0, 1);
    flush_entry(vp, 0, WINDOW(0));
    CHECK_EQ(STATUS(hypercall(CALL_FLUSH_LIST | CALL_REPS(1) | CALL_VARIABLE(1), INPUT(vp), 0)),
             INVALID_INPUT);
    CHECK_EQ(STATUS(hypercall(CALL_SPIN_WAIT | CALL_FAST | CALL_VARIABLE(1), 1, 0)),
             INVALID_INPUT);
    CHECK_EQ(STATUS(hypercall(CALL_IPI | CALL_FAST | CALL_VARIABLE(1), VECTOR_A, 1)),
             INVALID_INPUT);
}

TLFS_PROGRAM_TEST(TL0410, .privileges = TLFS_HV_ACCESS_HYPERCALL,
                  .hypercalls = TLFS_CALL_FLUSH | TLFS_CALL_CLUSTER_IPI | TLFS_CALL_SPIN_WAIT)

REGISTER_TLFS_TEST(TL0410, test,
                   "Variable header on each fixed header call fails",
                   TLFS_SPEC_V6_0B, "3.7.1");
