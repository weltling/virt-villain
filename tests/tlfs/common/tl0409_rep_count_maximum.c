/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 3.12 forbids input that crosses a page, also for the largest rep count. */
#include "tlfs/program.h"

TLFS_GUEST(TL0409)
{
    ENABLE_HYPERCALLS();
    CHECK_EQ(STATUS(flush_list(vp, read_cr3(), 0, 1, 4095)), INVALID_ALIGNMENT);
}

TLFS_PROGRAM_TEST(TL0409, .privileges = TLFS_HV_ACCESS_HYPERCALL, .hypercalls = TLFS_CALL_FLUSH)

REGISTER_TLFS_TEST(TL0409, test,
                   "Largest rep count with a list beyond the page fails",
                   TLFS_SPEC_V6_0B, "3.12");
