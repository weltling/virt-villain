/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 10.5 rejects reserved bits in the interrupt control fields. */
#include "tlfs/program.h"

TLFS_GUEST(TL0256)
{
    ENABLE_HYPERCALLS();
    apic_enable();
    for (unsigned byte = 5; byte < 8; ++byte) {
        ipi_input_ex(vp, VECTOR_A | UINT64_C(1) << 8 * byte, SET_SPARSE, 1, 1);
        CHECK_EQ(STATUS(cluster_ipi_ex(vp, 1)), INVALID_PARAMETER);
    }
    EXPECT_QUIET();
}

TLFS_PROGRAM_TEST(TL0256, .privileges = TLFS_HV_ACCESS_HYPERCALL,
                  .hypercalls = TLFS_CALL_CLUSTER_IPI | TLFS_CALL_EX_MASKS)

REGISTER_TLFS_TEST(TL0256, test, "VP set IPI rejects nonzero reserved bytes",
                   TLFS_SPEC_V6_0B, "10.5");
