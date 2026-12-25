/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 9.4 ignores the processor mask when HV_FLUSH_ALL_PROCESSORS is set. */
#include "tlfs/program.h"

TLFS_GUEST(TL0091)
{
    ENABLE_HYPERCALLS();
    flush_entry(vp, 0, WINDOW(0));
    CHECK_LOCAL_REMAP(flush_space(vp, read_cr3(), FLUSH_ALL_PROCESSORS, 0));
    CHECK_LOCAL_REMAP(flush_list(vp, read_cr3(), FLUSH_ALL_PROCESSORS, 0, 1));
}

TLFS_PROGRAM_TEST(TL0091, .privileges = TLFS_HV_ACCESS_HYPERCALL, .hypercalls = TLFS_CALL_FLUSH)

REGISTER_TLFS_TEST(TL0091, test, "ALL_PROCESSORS ignores a zero processor mask and succeeds",
                   TLFS_SPEC_V6_0B, "9.4");
