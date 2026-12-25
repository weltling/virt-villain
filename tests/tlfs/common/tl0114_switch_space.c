/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 9.4 switches the address space and updates CR3. */
#include "tlfs/program.h"

TLFS_GUEST(TL0114)
{
    ENABLE_HYPERCALLS();
    uint64_t space = build_space(8);
    store(PAGE(0), MARK(0));
    store(PAGE(11), PAGE(0) | PTE_RW);
    CHECK_EQ(STATUS(hypercall(CALL_SWITCH_SPACE | CALL_FAST, space, 0)), 0);
    CHECK_EQ(read_cr3(), space);
    CHECK_EQ(load(WINDOW(0)), MARK(0));
}

TLFS_PROGRAM_TEST(TL0114, .privileges = TLFS_HV_ACCESS_HYPERCALL,
                  .hypercalls = TLFS_CALL_SWITCH_SPACE)

REGISTER_TLFS_TEST(TL0114, test, "HvSwitchVirtualAddressSpace loads the new CR3 and its mappings",
                   TLFS_SPEC_V6_0B, "9.4");
