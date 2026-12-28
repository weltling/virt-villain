/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 11.5 describes messages and events that the parent sends to a SINT. */
#include "tlfs/parent.h"

static test_result_t call(struct tlfs_parent *parent, unsigned vp, unsigned code)
{
    (void)vp;
    (void)code;
    PARENT_EQ(parent_signal(parent, 1, 1, 7), 0);
    return TEST_PASS;
}

TLFS_GUEST(TL0941)
{
    enum { ROUNDS = 1000 };
    if (vp == 1) {
        synic_enable(PAGE(0));
        wrmsr(MSR_SIEFP, PAGE(1) | ENABLE);
        wrmsr(MSR_SINT(1), VECTOR_A);
    }
    SYNC();
    for (uint64_t i = 1; i <= ROUNDS; ++i) {
        if (vp == 0) {
            PARENT_CALL(0);
            WAIT(SHARED[0] == i);
        } else {
            uint32_t set = 0;
            /* The other flag in the same quadword changes at the same time. */
            while (!set) {
                __asm__ volatile ("lock btrq %2, %1; setc %b0"
                                  : "+q"(set), "+m"(*(volatile uint64_t *)(PAGE(1) + 256))
                                  : "Jr"((uint64_t)7) : "memory", "cc");
                __asm__ volatile ("lock xorq %1, %0"
                                  : "+m"(*(volatile uint64_t *)(PAGE(1) + 256))
                                  : "r"(UINT64_C(1) << 9) : "memory", "cc");
            }
            SHARED[0] = i;
        }
    }
}

TLFS_PROGRAM_TEST(TL0941, .vps = 2, .privileges = TLFS_ACCESS_SYNIC, .call = call)

REGISTER_TLFS_TEST(TL0941, test,
                   "Guest clear of a flag races with a new signal without a loss",
                   TLFS_SPEC_V6_0B, "11.5");
