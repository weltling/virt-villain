/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 7.10 lists the registers that a partition can access for its own VP. */
#include "tlfs/program.h"

TLFS_GUEST(TL0607)
{
    enum { NAME_ES = 0x00060000 };
    uint16_t selectors[8];
    __asm__ volatile ("mov %%es, %0; mov %%cs, %1; mov %%ss, %2; mov %%ds, %3"
                      : "=m"(selectors[0]), "=m"(selectors[1]), "=m"(selectors[2]),
                        "=m"(selectors[3]));
    __asm__ volatile ("mov %%fs, %0; mov %%gs, %1; sldt %2; str %3"
                      : "=m"(selectors[4]), "=m"(selectors[5]), "=m"(selectors[6]),
                        "=m"(selectors[7]));
    ENABLE_HYPERCALLS();
    register_input(vp);
    for (unsigned i = 0; i < 8; ++i)
        register_name(vp, i, NAME_ES + i);
    CHECK_EQ(STATUS(get_registers(vp, 8)), 0);
    /* The selector follows the base and the limit. */
    for (unsigned i = 0; i < 8; ++i)
        CHECK_EQ(load(OUTPUT(vp) + 16 * i + 8) >> 32 & 0xffff, selectors[i]);
    CHECK_EQ(load(OUTPUT(vp) + 16 * 5), (uintptr_t)state);
}

TLFS_PROGRAM_TEST(TL0607, .privileges = TLFS_HV_ACCESS_HYPERCALL,
                  .call_privileges = TLFS_ACCESS_VP_REGISTERS)

REGISTER_TLFS_TEST(TL0607, test,
                   "Child reads all eight segment registers of its own VP",
                   TLFS_SPEC_V6_0B, "7.10");
