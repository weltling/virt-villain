/* SPDX-License-Identifier: Apache-2.0 */
/*
 * EMUA0004: Every addressing form without writeback reaches the same register.
 *
 * DDI0487 section C1.3.3: the address is a base with an offset, a base with an
 * extended and scaled register or a label. Section D24.2.46 gives all of them a
 * description of the abort, and acquire, release and unprivileged forms too.
 */
#include "machine/emu.h"

#define VALUE UINT64_C(0xf1e2d3c4)

static test_result_t addressing(void *context)
{
    (void)context;
    struct emu_device device;
    unsigned failures = 0;
    EMU_OPEN(&device);
    const struct emu_operand *dword = &device.dword;
    /* The base in X1 or SP and the index in X2 of one form */
#define CHECK(text, base, index) do { \
    struct emu_case test = EMU_CASE(&device, dword, VALUE, text); \
    test.regs.x[1] = EMU_AT(base); \
    test.regs.x[2] = (uint64_t)(index); \
    failures += emu_compare(&device, &test, NULL); \
} while (0)
    CHECK("ldr w0, [x1, #4092]", -4092, 0);
    CHECK("str w3, [x1, #256]", -256, 0);
    CHECK("ldur w0, [x1, #-3]", 3, 0);
    CHECK("stur w3, [x1, #255]", -255, 0);
    CHECK("ldr w0, [x1, x2]", -0x1000, 0x1000);
    CHECK("ldr w0, [x1, x2, lsl #2]", 64, -16);
    /* Only the lower half of the index counts. */
    CHECK("ldr w0, [x1, w2, uxtw]", -INT64_C(0x90000000), UINT64_C(0x1234567890000000));
    CHECK("ldr w0, [x1, w2, sxtw #2]", 64, UINT64_C(0x12345678fffffff0));
    CHECK("str w3, [x1, w2, sxtw]", 16, UINT64_C(0x12345678fffffff0));
    CHECK("ldtr w0, [x1]", 0, 0);
    CHECK("sttr w3, [x1]", 0, 0);
    CHECK("ldar w0, [x1]", 0, 0);
    CHECK("stlr w3, [x1]", 0, 0);
    CHECK(".arch_extension rcpc; ldapr w0, [x1]", 0, 0);
#undef CHECK
    struct emu_case test = EMU_CASE(&device, &device.block, VALUE, "ldr w0, [sp, #4]");
    test.regs.sp = EMU_OPERAND;
    failures += emu_compare(&device, &test, NULL);
    test = EMU_CASE(&device, dword, VALUE, "ldr w0, .");
    test.patch = EMU_PATCH_LITERAL;
    failures += emu_compare(&device, &test, NULL);
    return failures ? TEST_FAIL : TEST_PASS;
}

REGISTER_MACHINE_TEST(EMUA0004, addressing, "Every addressing form reaches a device",
                      MACHINE_ARM_ARM, "C1.3.3");
