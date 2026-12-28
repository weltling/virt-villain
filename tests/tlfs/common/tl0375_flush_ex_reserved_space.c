/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 9.4 rejects an address space ID with reserved CR3 bits. */
#include "tlfs/program.h"

TLFS_GUEST(TL0375)
{
    ENABLE_HYPERCALLS();
    flush_input_ex(vp, 0, SET_SPARSE, 1, 1);
    store(INPUT(vp), read_cr3() | UINT64_C(1) << 52);
    CHECK_EQ(STATUS(flush_space_ex(vp, 1)), INVALID_PARAMETER);
}

TLFS_PROGRAM_TEST(TL0375, .privileges = TLFS_HV_ACCESS_HYPERCALL,
                  .hypercalls = TLFS_CALL_FLUSH | TLFS_CALL_EX_MASKS)

REGISTER_TLFS_TEST(TL0375, test,
                   "Ex flush rejects reserved CR3 bits",
                   TLFS_SPEC_V6_0B, "9.4");
