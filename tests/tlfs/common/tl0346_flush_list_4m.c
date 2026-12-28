/* SPDX-License-Identifier: Apache-2.0 */
/*
 * TLFS 6.0b section 9.4 flushes the entire large page that contains a listed address, which has 4
 * MiB or 2 MiB.
 */
#include "tlfs/program.h"

TLFS_GUEST(TL0346)
{
    ENABLE_HYPERCALLS();
    store(PAGE(0), 0x11111111);
    store(PAGE(1), 0x22222222);
    uint32_t address = LARGE32 + (uint32_t)PAGE(0);
    uint64_t table = PAGE(12), entry = PAGE(8) + 4 * (LARGE32 >> 22);
    build_paging32(state, 8, 0);
    store32(table + 4 * (PAGE(0) >> 12), (uint32_t)PAGE(1) | PTE_RW);
    uint32_t value = (uint32_t)table | PTE_RW;
    state->paging32.address = address;
    state->paging32.entry = (uint32_t)entry;
    state->paging32.value = value;
    flush_input(vp, state->paging32.cr3, 0, 1);
    flush_entry(vp, 0, LARGE32);
    state->regs32[REG32_EAX] = CALL_FLUSH_LIST;
    state->regs32[REG32_EDX] = 1;
    state->regs32[REG32_ECX] = (uint32_t)INPUT(vp);
    paging32(state);
    CHECK_EQ(state->paging32.before, 0x11111111);
    CHECK_EQ(state->paging32.after, 0x22222222);
    CHECK_EQ(state->regs32[REG32_EAX] & 0xffff, 0);
}

TLFS_PROGRAM_TEST(TL0346, .privileges = TLFS_HV_ACCESS_HYPERCALL, .hypercalls = TLFS_CALL_FLUSH)

REGISTER_TLFS_TEST(TL0346, test,
                   "Address list flush removes a 4 MiB page in 32 bit paging",
                   TLFS_SPEC_V6_0B, "9.4");
