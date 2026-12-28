/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 9.4 identifies an address space by its CR3 value, which includes the PCID. */
#include "tlfs/program.h"

TLFS_GUEST(TL0368)
{
    enum { PCIDE = 1 << 17 };
    const uint64_t space = read_cr3();
    if (!cpu_has_pcid())
        UNSUPPORTED();
    ENABLE_HYPERCALLS();
    write_cr4(read_cr4() | PCIDE);
    store(PAGE(0), MARK(0));
    store(PAGE(1), MARK(1));
    map(0, PAGE(0) | PTE_RW);
    write_cr3(space | 1);
    CHECK_EQ(load(WINDOW(0)), MARK(0));
    map(0, PAGE(1) | PTE_RW);
    CHECK_EQ(STATUS(flush_space(vp, space | 1, 0, 1)), 0);
    CHECK_EQ(load(WINDOW(0)), MARK(1));
}

TLFS_PROGRAM_TEST(TL0368, .privileges = TLFS_HV_ACCESS_HYPERCALL, .hypercalls = TLFS_CALL_FLUSH)

REGISTER_TLFS_TEST(TL0368, test,
                   "PCID tagged translations are removed by an address space flush",
                   TLFS_SPEC_V6_0B, "9.4");
