/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 16.11 maps the host state fields of the enlightened VMCS. */
#include "tlfs/nested.h"

TLFS_NESTED(TL1244)
{
    NESTED_CALL(1);
}

TLFS_GUEST(TL1244)
{
    SETUP_NESTED(TL1244);
    struct { uint16_t limit; uint64_t base; } __attribute__((packed)) table;
    uint16_t tr;
    /* Copies of the descriptor tables at other addresses. */
    for (unsigned i = 0; i < TLFS_STATE_PAGE; i += 8) {
        store(PAGE(0) + i, load(TLFS_STATE_GDT + i));
        store(PAGE(1) + i, load(TLFS_STATE_IDT + i));
    }
    vmcs->host_gdtr_base = PAGE(0);
    vmcs->host_idtr_base = PAGE(1);
    EXPECT_CALL(vmcs, 1);
    __asm__ volatile ("sgdt %0; str %1" : "=m"(table), "=m"(tr));
    CHECK_EQ(table.base, PAGE(0));
    CHECK_EQ(table.limit, 0xffff);
    CHECK_EQ(tr, vmcs->host_tr);
    __asm__ volatile ("sidt %0" : "=m"(table));
    CHECK_EQ(table.base, PAGE(1));
    CHECK_EQ(table.limit, 0xffff);
    /* The task register still selects the interrupt stack. */
    state->fault = 0;
    TRY("ud2", :: TRY_INPUT : "r11", "memory", "cc");
    CHECK_FAULT(state->fault, VECTOR_UD);
}

TLFS_PROGRAM_TEST(TL1244, .nested = true, .privileges = TLFS_ACCESS_APIC)

REGISTER_TLFS_TEST(TL1244, test,
                   "Host descriptor tables and task register are loaded on exit",
                   TLFS_SPEC_V6_0B, "16.11");
