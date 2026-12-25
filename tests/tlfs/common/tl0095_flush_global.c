/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 9.4 flushes global mappings unless HV_FLUSH_NON_GLOBAL_MAPPINGS_ONLY is set. */
#include "tlfs/program.h"

TLFS_GUEST(TL0095)
{
    ENABLE_HYPERCALLS();
    store(PAGE(0), MARK(0));
    store(PAGE(1), MARK(1));
    map(0, PAGE(0) | PTE_RW | PTE_GLOBAL);
    CHECK_EQ(load(WINDOW(0)), MARK(0));
    map(0, PAGE(1) | PTE_RW | PTE_GLOBAL);
    CHECK_EQ(STATUS(flush_space(vp, read_cr3(), 0, 1)), 0);
    CHECK_EQ(load(WINDOW(0)), MARK(1));
}

TLFS_PROGRAM_TEST(TL0095, .privileges = TLFS_HV_ACCESS_HYPERCALL, .hypercalls = TLFS_CALL_FLUSH)

REGISTER_TLFS_TEST(TL0095, test, "Address space flush without NON_GLOBAL removes global mappings",
                   TLFS_SPEC_V6_0B, "9.4");
