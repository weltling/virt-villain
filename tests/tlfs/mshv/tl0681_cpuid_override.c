/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 8.1 lets the parent change the result of a CPUID leaf. */
#include "tlfs/parent.h"

static test_result_t prepare(struct tlfs_parent *parent)
{
    enum { CALL_REGISTER_INTERCEPT_RESULT = 0x0091 };
    const struct {
        uint64_t partition;
        uint32_t vp, type;
        uint32_t eax, ecx;
        uint8_t subleaf_specific, always_override;
        uint16_t padding;
        /* Value and mask of EAX, EBX, ECX and EDX. */
        uint32_t result[8];
        uint32_t padding2;
    } input = {
        .type = INTERCEPT_CPUID, .eax = 0x80000002, .always_override = 1,
        .result = {0x11223344, UINT32_MAX},
    };
    PARENT_EQ(parent_hypercall(parent, 0, CALL_REGISTER_INTERCEPT_RESULT, 0, &input,
                               sizeof(input) - sizeof(input.padding2), NULL, 0), 0);
    return TEST_PASS;
}

TLFS_GUEST(TL0681)
{
    uint32_t regs[4];
    for (unsigned i = 0; i < 100; ++i) {
        cpuid(0x80000002, regs);
        CHECK_EQ(regs[0], 0x11223344);
    }
    cpuid(0x80000003, regs);
    CHECK_NE(regs[0], 0x11223344);
}

TLFS_PROGRAM_TEST(TL0681, .prepare = prepare)

REGISTER_TLFS_TEST(TL0681, test,
                   "CPUID override for one leaf persists across executions",
                   TLFS_SPEC_V6_0B, "8.1");
