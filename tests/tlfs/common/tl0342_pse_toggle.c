/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 9.1 removes all translations when CR4.PSE changes. */
#include "tlfs/program.h"

TLFS_GUEST(TL0342)
{
    store(PAGE(0), 0x11111111);
    store(PAGE(1), 0x22222222);
    uint32_t address = (uint32_t)WINDOW(0);
    uint64_t entry = PAGE(10) + 4 * 512;
    build_paging32(state, 8, 0);
    store32(entry, (uint32_t)PAGE(0) | PTE_RW);
    uint32_t value = (uint32_t)PAGE(1) | PTE_RW;
    state->paging32.address = address;
    state->paging32.entry = (uint32_t)entry;
    state->paging32.value = value;
    state->paging32.toggle = CR4_PSE;
    paging32(state);
    CHECK_EQ(state->paging32.before, 0x11111111);
    CHECK_EQ(state->paging32.after, 0x22222222);
}

TLFS_PROGRAM_TEST(TL0342)

REGISTER_TLFS_TEST(TL0342, test,
                   "Toggling CR4.PSE removes all translations in 32 bit paging",
                   TLFS_SPEC_V6_0B, "9.1");
