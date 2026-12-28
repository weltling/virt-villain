/* SPDX-License-Identifier: Apache-2.0 */
/*
 * TLFS 6.0b section 9.4 applies the flush to every address space with
 * HV_FLUSH_ALL_VIRTUAL_ADDRESS_SPACES.
 */
#include "tlfs/program.h"

TLFS_GUEST(TL0370)
{
    enum { PCIDE = 1 << 17 };
    const uint64_t keep = UINT64_C(1) << 63, space = read_cr3();
    if (!cpu_has_pcid())
        UNSUPPORTED();
    ENABLE_HYPERCALLS();
    write_cr4(read_cr4() | PCIDE);
    store(PAGE(0), MARK(0));
    store(PAGE(1), MARK(1));
    map(0, PAGE(0) | PTE_RW);
    write_cr3(space | 1);
    CHECK_EQ(load(WINDOW(0)), MARK(0));
    write_cr3(space | 2);
    CHECK_EQ(load(WINDOW(0)), MARK(0));
    map(0, PAGE(1) | PTE_RW);
    flush_entry(vp, 0, WINDOW(0));
    CHECK_EQ(STATUS(flush_list(vp, 0, FLUSH_ALL_SPACES, 1, 1)), 0);
    CHECK_EQ(load(WINDOW(0)), MARK(1));
    /* Bit 63 keeps the translations of the PCID. */
    write_cr3(space | 1 | keep);
    CHECK_EQ(load(WINDOW(0)), MARK(1));
}

TLFS_PROGRAM_TEST(TL0370, .privileges = TLFS_HV_ACCESS_HYPERCALL, .hypercalls = TLFS_CALL_FLUSH)

REGISTER_TLFS_TEST(TL0370, test,
                   "Address list flush covers both PCIDs that map the address with all spaces",
                   TLFS_SPEC_V6_0B, "9.4");
