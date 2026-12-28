/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 7.8 lets the parent read and write the registers of a virtual processor. */
#include "tlfs/parent.h"

static test_result_t call(struct tlfs_parent *parent, unsigned vp, unsigned code)
{
    (void)code;
    union hv_register_value value;
    for (unsigned i = 0; i < 8; ++i) {
        PARENT_TRY(parent_get_value(parent, vp, REG_FP_MMX0 + i, &value));
        PARENT_EQ(value.words[0], MARK(i));
        value.words[0] = MARK(0x100 + i);
        PARENT_TRY(parent_set_value(parent, vp, REG_FP_MMX0 + i, value));
    }
    /* The x87 control word is the low word. MXCSR is the third doubleword. */
    PARENT_TRY(parent_get_value(parent, vp, REG_FP_CONTROL, &value));
    PARENT_EQ(value.words[0] & 0xffff, 0x027f);
    value.words[0] = (value.words[0] & ~UINT64_C(0xffff)) | 0x0b7f;
    PARENT_TRY(parent_set_value(parent, vp, REG_FP_CONTROL, value));
    PARENT_TRY(parent_get_value(parent, vp, REG_XMM_CONTROL, &value));
    PARENT_EQ(value.words[1] & UINT32_MAX, 0x1f80 | 0x2000);
    value.words[1] = (value.words[1] & ~(uint64_t)UINT32_MAX) | 0x1f80 | 0x4000;
    return parent_set_value(parent, vp, REG_XMM_CONTROL, value);
}

TLFS_GUEST(TL0750)
{
    uint32_t mxcsr = 0x1f80 | 0x2000;
    uint16_t control = 0x027f;
    for (unsigned i = 0; i < 8; ++i)
        store(PAGE(0) + 8 * i, MARK(i));
    __asm__ volatile ("fninit\n\t"
                      "fldcw %[control]\n\t"
                      "ldmxcsr %[mxcsr]\n\t"
                      ".irp n, 0, 1, 2, 3, 4, 5, 6, 7\n\t"
                      "movq 8 * \\n(%[in]), %%mm\\n\n\t"
                      ".endr\n\t"
                      "out %%al, %[port]\n\t"
                      ".irp n, 0, 1, 2, 3, 4, 5, 6, 7\n\t"
                      "movq %%mm\\n, 8 * \\n(%[out])\n\t"
                      ".endr\n\t"
                      "stmxcsr %[mxcsr]\n\t"
                      "fnstcw %[control]\n\t"
                      "emms"
                      : [control] "+m"(control), [mxcsr] "+m"(mxcsr)
                      : [in] "r"(PAGE(0)), [out] "r"(PAGE(1)), "a"(TLFS_HOST_PARENT),
                        [port] "i"(TLFS_STATE_HOST_PORT) : "memory");
    for (unsigned i = 0; i < 8; ++i)
        CHECK_EQ(load(PAGE(1) + 8 * i), MARK(0x100 + i));
    CHECK_EQ(control, 0x0b7f);
    CHECK_EQ(mxcsr, 0x1f80 | 0x4000);
}

TLFS_PROGRAM_TEST(TL0750, .call = call)

REGISTER_TLFS_TEST(TL0750, test,
                   "MMX, x87 and SSE control registers pass between the parent and the guest",
                   TLFS_SPEC_V6_0B, "7.8");
