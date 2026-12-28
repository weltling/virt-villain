/* SPDX-License-Identifier: Apache-2.0 */
/*
 * TLFS 6.0b section 2.4 reports the number of physical address bits that the hardware implements.
 */
#include "tlfs/program.h"

TLFS_GUEST(TL0557)
{
    uint32_t recommended[4], processor[4];
    cpuid(0x40000004, recommended);
    cpuid(0x80000008, processor);
    /* Zero means that the hypervisor does not report the width. */
    if (!(recommended[2] & 0x7f))
        UNSUPPORTED();
    /* The virtual processor can report fewer bits than the hardware implements. */
    CHECK_GE(recommended[2] & 0x7f, processor[0] & 0xff);
}

TLFS_PROGRAM_TEST(TL0557)

REGISTER_TLFS_TEST(TL0557, test,
                   "Hardware physical address width covers the processor leaf",
                   TLFS_SPEC_V6_0B, "2.4");
