/* SPDX-License-Identifier: Apache-2.0 */
/*
 * TLFS 6.0b section 9.4 flushes mappings without the global bit when
 * HV_FLUSH_NON_GLOBAL_MAPPINGS_ONLY is set.
 */
#include "tlfs/program.h"

TLFS_GUEST(TL0096)
{
    ENABLE_HYPERCALLS();
    CHECK_LOCAL_REMAP(flush_space(vp, read_cr3(), FLUSH_NON_GLOBAL, 1));
}

TLFS_PROGRAM_TEST(TL0096, .privileges = TLFS_HV_ACCESS_HYPERCALL, .hypercalls = TLFS_CALL_FLUSH)

REGISTER_TLFS_TEST(TL0096, test, "NON_GLOBAL address space flush still removes nonglobal mappings",
                   TLFS_SPEC_V6_0B, "9.4");
