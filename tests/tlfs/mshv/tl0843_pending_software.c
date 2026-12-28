/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 7.9 describes the pending interruption register. */
#include "tlfs/parent.h"

static test_result_t call(struct tlfs_parent *parent, unsigned vp, unsigned code)
{
    (void)code;
    return parent_set(parent, vp, REG_PENDING_INTERRUPTION,
                      PENDING(PENDING_SOFTWARE_INTERRUPT, 0x60) | PENDING_LENGTH(2));
}

TLFS_GUEST(TL0843)
{
    apic_enable();
    /* The parent provides the event for the instruction behind the port access. */
    __asm__ volatile ("outb %%al, %[port]\n\tint $0x60"
                      :: "a"(TLFS_HOST_PARENT), [port] "i"(TLFS_STATE_HOST_PORT) : "memory", "cc");
    /* The interrupt returns behind the INT instruction. */
    CHECK_EQ(state->interrupts, 1);
    CHECK_EQ(state->vectors[0], 0x60);
}

TLFS_PROGRAM_TEST(TL0843, .lapic = true, .call = call)

REGISTER_TLFS_TEST(TL0843, test,
                   "Pending software interrupt continues behind its instruction",
                   TLFS_SPEC_V6_0B, "7.9");
