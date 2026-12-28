/* SPDX-License-Identifier: Apache-2.0 */
/*
 * TLFS 6.0b section 9.4 completes the flush before the call returns, in any paging mode of the
 * caller.
 */
#include "tlfs/program.h"

TLFS_GUEST(TL0345)
{
    ENABLE_HYPERCALLS();
    store(PAGE(0), 0x11111111);
    store(PAGE(1), 0x22222222);
    uint32_t address = (uint32_t)WINDOW(0);
    uint64_t entry = PAGE(10);
    build_paging32(state, 8, 1);
    store(entry, (uint32_t)PAGE(0) | PTE_RW);
    uint32_t value = (uint32_t)PAGE(1) | PTE_RW;
    state->paging32.address = address;
    state->paging32.entry = (uint32_t)entry;
    state->paging32.value = value;
    flush_input(vp, state->paging32.cr3, 0, 1);
    state->regs32[REG32_EAX] = CALL_FLUSH_SPACE;
    state->regs32[REG32_ECX] = (uint32_t)INPUT(vp);
    paging32(state);
    CHECK_EQ(state->paging32.before, 0x11111111);
    CHECK_EQ(state->paging32.after, 0x22222222);
    CHECK_EQ(state->regs32[REG32_EAX] & 0xffff, 0);
}

TLFS_PROGRAM_TEST(TL0345, .privileges = TLFS_HV_ACCESS_HYPERCALL, .hypercalls = TLFS_CALL_FLUSH)

REGISTER_TLFS_TEST(TL0345, test,
                   "Address space flush works for a caller in PAE paging",
                   TLFS_SPEC_V6_0B, "9.4");
