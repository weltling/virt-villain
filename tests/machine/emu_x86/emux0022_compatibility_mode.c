/* SPDX-License-Identifier: Apache-2.0 */
/*
 * EMUX0022: 32 bit code of a 64 bit guest accesses a device.
 *
 * SDM volume 2, section 2.2.1.6 and MOV: the same bytes mean different things
 * in compatibility mode. A displacement without a base is an absolute address
 * instead of an offset from RIP, A1h and A3h carry an address of 4 bytes, PUSH
 * and POP move 4 bytes and 63h is ARPL instead of MOVSXD. An emulator has to
 * take the mode from the code segment.
 */
#include "machine/emu.h"

#define CASE(operand, initial, text, refuse) ({ \
    struct emu_case case_ = EMU_NARROW_CASE(&device, operand, initial, text); \
    case_.may_refuse = refuse; \
    emu_compare(&device, &case_, NULL); \
})
#define CHECK(operand, initial, text) CASE(operand, initial, text, 0)
#define TRY(operand, initial, text) CASE(operand, initial, text, 1)

static test_result_t compatibility_mode(void *context)
{
    (void)context;
    struct emu_device device;
    unsigned failures = 0;
    EMU_OPEN(&device);
    emu_load_segments(EMU_USER_DS, EMU_USER_DS);
    failures += CHECK(&device.byte, 0xa5, "mov ah, [edi]");
    failures += CHECK(&device.byte, 0xa5, "mov dx, [edi]");
    failures += CHECK(&device.dword, 0xf1e2d3c4, "mov eax, [edi]");
    failures += CHECK(&device.dword, 0, "mov [edi], ecx");
    failures += CHECK(&device.dword, 0, "mov dword ptr [edi], 0x89abcdef");
    failures += CHECK(&device.dword, 0xf1e2d3c4, "mov edx, ds:[0x11223344]");
    failures += CHECK(&device.dword, 0, "mov ds:[0x11223344], edx");
    failures += CHECK(&device.dword, 0xf1e2d3c4, ".byte 0xa1, 0x44, 0x33, 0x22, 0x11");
    failures += CHECK(&device.dword, 0, ".byte 0xa3, 0x44, 0x33, 0x22, 0x11");
    failures += CHECK(&device.dword, 0xf1e2d3c4, "cmp edx, [edi]");
    failures += CHECK(&device.dword, 0, "movsd");
    failures += CHECK(&device.dword, 0xf1e2d3c4, "inc dword ptr [edi]");
    /* An emulator may lack these, but must not run the 64 bit variant instead. */
    failures += TRY(&device.dword, 0xf1e2d3c4, "push dword ptr [edi]; pop eax");
    failures += TRY(&device.dword, 0, "push ecx; pop dword ptr [edi]");
    failures += TRY(&device.byte, 0xa4, "arpl [edi], dx");
    emu_load_segments(0, 0);
    return failures ? TEST_FAIL : TEST_PASS;
}

REGISTER_MACHINE_TEST(EMUX0022, compatibility_mode, "32 bit code of a 64 bit guest uses a device",
                      MACHINE_SDM_2, "2.2.1.6");
