/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 9.2 leaves the choice of the mapping attributes to the guest. */
#include "tlfs/program.h"

TLFS_GUEST(TL0512)
{
    /* PWT and PCD select an uncached mapping. */
    map(1, PAGE(2) | PTE_RW | 0x18);
    ENABLE_HYPERCALLS();
    store(WINDOW(1), read_cr3());
    store(WINDOW(1) + 8, 0);
    store(WINDOW(1) + 16, 1);
    CHECK_LOCAL_REMAP(hypercall(CALL_FLUSH_SPACE, PAGE(2), 0));
}

TLFS_PROGRAM_TEST(TL0512, .privileges = TLFS_HV_ACCESS_HYPERCALL, .hypercalls = TLFS_CALL_FLUSH)

REGISTER_TLFS_TEST(TL0512, test,
                   "Hypercall input in an uncached mapping is read correctly",
                   TLFS_SPEC_V6_0B, "9.2");
