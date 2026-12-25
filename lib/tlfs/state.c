/* SPDX-License-Identifier: Apache-2.0 */
#include <inttypes.h>
#include <stddef.h>
#include <string.h>

#define RIG_TAG "tlfs"
#include "tlfs/state.h"

#define HYPERCALL UINT32_C(0x40000001)
#define RECOMMENDATIONS UINT32_C(0x40000004)
#define VP_RUNTIME UINT32_C(0x40000010)
#define CLOCK UINT32_C(0x40000020)
#define TSC_PAGE UINT32_C(0x40000021)
#define EOI_MSR UINT32_C(0x40000070)
#define TPR_MSR UINT32_C(0x40000072)
#define SCONTROL UINT32_C(0x40000080)
#define SVERSION UINT32_C(0x40000081)
#define SIEFP UINT32_C(0x40000082)
#define SIMP UINT32_C(0x40000083)
#define EOM UINT32_C(0x40000084)
#define SINT0 UINT32_C(0x40000090)
#define STIMER0 UINT32_C(0x400000b0)
#define COUNT0 (STIMER0 + 1)
#define GUEST_IDLE UINT32_C(0x400000f0)
#define GS_BASE UINT32_C(0xc0000101)
#define ENABLE UINT64_C(1)
#define LOCK UINT64_C(2)
#define PERIODIC UINT64_C(2)
#define AUTOENABLE UINT64_C(8)
#define DIRECT (UINT64_C(1) << 12)
#define MASKED (UINT64_C(1) << 16)
#define AUTO_EOI (UINT64_C(1) << 17)
#define TIMER_SINT (UINT64_C(1) << 16)
#define TIMER_INTERVAL UINT64_C(100000)
#define TIMER_TIMEOUT UINT64_C(5000000)
#define RUNTIME_TIMEOUT UINT64_C(20000000)
#define TIMER_MESSAGE UINT32_C(0x80000010)
#define LOCAL_FLUSH UINT32_C(2)
#define REMOTE_FLUSH UINT32_C(4)
#define CLUSTER_IPI UINT32_C(0x400)
#define EX_MASKS UINT32_C(0x800)
#define NEVER_NOTIFY UINT32_C(0xffffffff)
#define CALL_FLUSH_SPACE UINT64_C(0x0002)
#define CALL_FLUSH_LIST UINT64_C(0x0003)
#define CALL_UNASSIGNED UINT64_C(0x0005)
#define CALL_SPIN_WAIT UINT64_C(0x0008)
#define CALL_CLUSTER_IPI UINT64_C(0x000b)
#define CALL_FLUSH_SPACE_EX UINT64_C(0x0013)
#define CALL_FLUSH_LIST_EX UINT64_C(0x0014)
#define CALL_CLUSTER_IPI_EX UINT64_C(0x0015)
#define CALL_POST_MESSAGE UINT64_C(0x005c)
#define CALL_SIGNAL_EVENT UINT64_C(0x005d)
#define CALL_FAST (UINT64_C(1) << 16)
#define CALL_VARIABLE(size) ((uint64_t)(size) << 17)
#define CALL_REPS(count) ((uint64_t)(count) << 32)
#define CALL_START(index) ((uint64_t)(index) << 48)
#define REPS_COMPLETE(result) ((result) >> 32 & 0xfff)
#define INVALID_CODE 2
#define INVALID_INPUT 3
#define INVALID_ALIGNMENT 4
#define INVALID_PARAMETER 5
#define INVALID_CONNECTION 0x12
#define SET_SPARSE 0
#define SET_ALL 1
#define UNKNOWN_CONNECTION UINT32_C(0xabcdef)
/* No x64 GPA space extends beyond 52 bits. */
#define GPA_LIMIT (UINT64_C(1) << 52)
#define APIC_BASE UINT32_C(0xfee00000)
#define APIC_TPR UINT32_C(0x80)
#define APIC_EOI UINT32_C(0xb0)
#define APIC_SPURIOUS UINT32_C(0xf0)
#define APIC_ISR (UINT32_C(0x100) + 0x10 * (TLFS_STATE_VECTOR / 32))
#define IN_SERVICE (UINT32_C(1) << (TLFS_STATE_VECTOR % 32))
#define OS_ID UINT64_C(0x8100000000000001)
#define SCRATCH(page) ((uint64_t)TLFS_STATE_SCRATCH + (page) * TLFS_STATE_PAGE)
#define FLUSH_VA UINT64_C(0x200000)
#define MARKER(index) (UINT64_C(0x544c465300000000) + (index))
#define CRASH_PARAMETER(index) MARKER(0x100 + (index))
#define ADDRESS UINT64_C(0xfffffffffffff000)
#define UD_VECTOR 6
#define KERNEL_CODE 0x08
#define KERNEL_DATA 0x10
#define PROTECTED_CODE 0x20
#define USER_CODE 0x28
#define USER_DATA 0x30
#define TSS_SELECTOR 0x38
#define GDT_ENTRIES 9
#define TSS_LIMIT 103
#define IOPL3 UINT64_C(0x3000)
/* GS relative offset of a field in the state of the current VP. */
#define FIELD(name) offsetof(struct tlfs_state, name)
/* Absolute address of a field in the state of VP0. */
#define VP0(name) (TLFS_STATE_DATA + offsetof(struct tlfs_state_data, vp[0].name))
#define CONFIG(name) (TLFS_STATE_DATA + offsetof(struct tlfs_state_data, name))
/* Real mode data segments start at TLFS_STATE_BASE. */
#define REAL(address) ((address) - TLFS_STATE_BASE)

enum {
    COMPLETE = 1, CHECK_FAILED, FEATURE_MISSING, NOT_RECOMMENDED, CLOCK_UNAVAILABLE,
    GP_EXPECTED, GP_MISSING, UD_EXPECTED, UD_MISSING,
};

/* Real mode code calls the hypercall page within one 64 KiB code segment. */
_Static_assert(TLFS_STATE_CODE + TLFS_STATE_CODE_SIZE - TLFS_STATE_SCRATCH <= 0x10000,
               "TLFS real mode code must reach the hypercall page");
_Static_assert(TLFS_STATE_CODE + TLFS_STATE_CODE_SIZE - TLFS_STATE_BASE <= TLFS_STATE_SIZE,
               "TLFS state guest code must fit in guest RAM");

enum { EAX, EBX, ECX, EDX };

struct timer_message {
    volatile uint32_t type;
    uint8_t reserved[12];
    volatile uint32_t timer;
    uint32_t reserved2;
    volatile uint64_t expiration;
    volatile uint64_t delivery;
};

struct reference_page {
    volatile uint32_t sequence;
    uint32_t reserved;
    volatile uint64_t scale;
    volatile int64_t offset;
};

/* Guest code runs with CR4.OSFXSR clear and must not use SSE. */
#pragma GCC push_options
#pragma GCC target("general-regs-only")

static inline __attribute__((always_inline)) uint64_t rdmsr(uint32_t msr)
{
    uint32_t lo, hi;
    __asm__ volatile ("rdmsr" : "=a"(lo), "=d"(hi) : "c"(msr) : "memory");
    return ((uint64_t)hi << 32) | lo;
}

static inline __attribute__((always_inline)) void wrmsr(uint32_t msr, uint64_t value)
{
    __asm__ volatile ("wrmsr" :: "c"(msr), "a"((uint32_t)value),
                      "d"((uint32_t)(value >> 32)) : "memory");
}

static inline __attribute__((always_inline)) void cpuid(uint32_t leaf, uint32_t *eax,
                                                        uint32_t *ebx, uint32_t *edx)
{
    uint32_t ecx = 0;
    __asm__ volatile ("cpuid" : "+a"(leaf), "=b"(*ebx), "+c"(ecx), "=d"(*edx));
    *eax = leaf;
}

/* The hypervisor emulates only plain MOV forms for local APIC registers. */
static inline __attribute__((always_inline)) void apic_write(uint32_t reg, uint32_t value)
{
    __asm__ volatile ("movl %0, (%1)" :: "r"(value), "r"((uintptr_t)APIC_BASE + reg) : "memory");
}

static inline __attribute__((always_inline)) uint64_t hypercall(uint64_t control, uint64_t input,
                                                                uint64_t output)
{
    register uint64_t r8 __asm__("r8") = output;
    uint64_t result;
    /* The call pushes below RSP. Step over the red zone of the caller. */
    __asm__ volatile ("lea -128(%%rsp), %%rsp\n\t"
                      "call *%[page]\n\t"
                      "lea 128(%%rsp), %%rsp"
                      : "=a"(result), "+c"(control), "+d"(input), "+r"(r8)
                      : [page] "r"(SCRATCH(0))
                      : "r9", "r10", "r11", "memory", "cc");
    return result;
}

static inline __attribute__((always_inline)) void yield(void)
{
    __asm__ volatile ("outb %%al, %0" :: "i"(TLFS_STATE_YIELD_PORT) : "memory");
}

static inline __attribute__((always_inline)) void wait_interrupt(uint64_t deadline)
{
    /* Interrupt frames are pushed below RSP. Step over the red zone of the caller. */
    __asm__ volatile ("lea -128(%%rsp), %%rsp\n\t"
                      "sti\n"
                      "1:\n\t"
                      "cmpl $0, %%gs:%c[count]\n\t"
                      "jne 2f\n\t"
                      "pause\n\t"
                      "mov %[clock], %%ecx\n\t"
                      "rdmsr\n\t"
                      "shl $32, %%rdx\n\t"
                      "or %%rdx, %%rax\n\t"
                      "cmp %[deadline], %%rax\n\t"
                      "jb 1b\n"
                      "2:\n\t"
                      "cli\n\t"
                      "lea 128(%%rsp), %%rsp"
                      :: [count] "i"(FIELD(interrupts)), [clock] "i"(CLOCK),
                         [deadline] "r"(deadline)
                      : "rax", "rcx", "rdx", "memory", "cc");
}

/* HvFlushVirtualAddressSpace input for VP0. Only 4 byte alignment is assumed. */
static inline __attribute__((always_inline)) void flush_header(uint64_t address)
{
    volatile uint32_t *input = (void *)(uintptr_t)address;
    input[0] = TLFS_STATE_BASE;
    input[1] = 0;
    input[2] = 0;
    input[3] = 0;
    input[4] = 1;
    input[5] = 0;
}

#define CHECK(got, want, relation) do {                       \
    uint64_t actual = (got), expected = (want);               \
    ++state->step;                                           \
    if (!(actual relation expected)) {                       \
        state->actual = actual;                              \
        state->expected = expected;                          \
        state->status = CHECK_FAILED;                        \
        goto done;                                           \
    }                                                        \
} while (0)

#define MISSING(result, leaf, reg, want, have) do {           \
    state->missing_leaf = (leaf);                            \
    state->missing_register = (reg);                         \
    state->expected = (want);                                \
    state->actual = (have);                                  \
    state->status = (result);                                \
    goto done;                                               \
} while (0)

/* Reached only when the access that should raise #GP completed. */
#define GP_MISSED(value) do {                                 \
    ++state->step;                                           \
    state->actual = (value);                                 \
    state->status = GP_MISSING;                              \
    goto done;                                               \
} while (0)

#define ENABLE_HYPERCALLS() do {                              \
    wrmsr(TLFS_HV_MSR_GUEST_OS_ID, OS_ID);                    \
    wrmsr(HYPERCALL, SCRATCH(0) | ENABLE);                    \
    CHECK(rdmsr(HYPERCALL) & ENABLE, ENABLE, ==);             \
} while (0)

extern const uint8_t __start_tlfs_state_code[], __stop_tlfs_state_code[];
extern const uint8_t __start_tlfs_state_gp[], __stop_tlfs_state_gp[];
extern const uint8_t __start_tlfs_state_irq[], __stop_tlfs_state_irq[];
extern const uint8_t __start_tlfs_state_code32[], __stop_tlfs_state_code32[];
extern const uint8_t __start_tlfs_state_code16[], __stop_tlfs_state_code16[];

__attribute__((used, naked, no_stack_protector, section("tlfs_state_gp")))
static void guest_gp(void)
{
    /* A nonzero continuation is armed only for the locked MSR write. */
    __asm__ volatile ("push %%rax\n\t"
                      "mov %%gs:%c0, %%rax\n\t"
                      "test %%rax, %%rax\n\t"
                      "jz 1f\n\t"
                      "mov %%rax, 16(%%rsp)\n\t"
                      "pop %%rax\n\t"
                      "add $8, %%rsp\n\t"
                      "iretq\n"
                      "1: outb %%al, %1\n\t"
                      "hlt"
                      :: "i"(FIELD(gp_resume)), "i"(TLFS_STATE_GP_PORT));
}

__attribute__((used, naked, no_stack_protector, section("tlfs_state_irq")))
static void guest_irq(void)
{
    /* AutoEOI leaves the vector out of service. End the interrupt only when it is in service. */
    __asm__ volatile ("push %%rax\n\t"
                      "push %%rcx\n\t"
                      "push %%rdx\n\t"
                      "mov %[clock], %%ecx\n\t"
                      "rdmsr\n\t"
                      "shl $32, %%rdx\n\t"
                      "or %%rdx, %%rax\n\t"
                      "mov %%rax, %%gs:%c[time]\n\t"
                      "mov %[isr], %%eax\n\t"
                      "mov (%%rax), %%edx\n\t"
                      "mov %%edx, %%gs:%c[service]\n\t"
                      "incl %%gs:%c[count]\n\t"
                      "test %[bit], %%edx\n\t"
                      "jz 1f\n\t"
                      "mov %[eoi], %%eax\n\t"
                      "movl $0, (%%rax)\n"
                      "1:\n\t"
                      "pop %%rdx\n\t"
                      "pop %%rcx\n\t"
                      "pop %%rax\n\t"
                      "iretq"
                      :: [clock] "i"(CLOCK), [time] "i"(FIELD(interrupt_time)),
                         [isr] "i"(APIC_BASE + APIC_ISR), [service] "i"(FIELD(in_service)),
                         [count] "i"(FIELD(interrupts)), [bit] "i"(IN_SERVICE),
                         [eoi] "i"(APIC_BASE + APIC_EOI));
}

/* Entered in flat 32 bit protected mode without paging. */
__attribute__((used, naked, no_stack_protector, section("tlfs_state_code32")))
static void guest_protected(void)
{
    /* Write the TPR MSR and read the APIC register, then write the register and read the MSR. */
    __asm__ volatile (".code32\n\t"
                      "mov %[leaf], %%eax\n\t"
                      "xor %%ecx, %%ecx\n\t"
                      "cpuid\n\t"
                      "mov %c[privileges], %%ecx\n\t"
                      "mov %%eax, %%edx\n\t"
                      "and %%ecx, %%edx\n\t"
                      "cmp %%ecx, %%edx\n\t"
                      "je 1f\n\t"
                      "mov %%eax, %c[actual]\n\t"
                      "mov %%ecx, %c[expected]\n\t"
                      "movl %[leaf], %c[missing_leaf]\n\t"
                      "movl %[missing], %c[status]\n\t"
                      "jmp 3f\n"
                      "1:\n\t"
                      "mov %[msr], %%ecx\n\t"
                      "mov $0x50, %%eax\n\t"
                      "xor %%edx, %%edx\n\t"
                      "wrmsr\n\t"
                      "mov %c[apic], %%eax\n\t"
                      "incl %c[step]\n\t"
                      "mov $0x50, %%edx\n\t"
                      "cmp %%edx, %%eax\n\t"
                      "jne 2f\n\t"
                      "movl $0x30, %c[apic]\n\t"
                      "rdmsr\n\t"
                      "incl %c[step]\n\t"
                      "mov %%edx, %c[actual_high]\n\t"
                      "test %%edx, %%edx\n\t"
                      "mov $0x30, %%edx\n\t"
                      "jne 2f\n\t"
                      "cmp %%edx, %%eax\n\t"
                      "jne 2f\n\t"
                      "movl %[complete], %c[status]\n\t"
                      "jmp 3f\n"
                      "2:\n\t"
                      "mov %%eax, %c[actual]\n\t"
                      "mov %%edx, %c[expected]\n\t"
                      "movl %[failed], %c[status]\n"
                      "3:\n\t"
                      "out %%al, %[port]\n\t"
                      "hlt\n\t"
                      ".code64"
                      :: [leaf] "i"(TLFS_HV_CPUID_FEATURES), [privileges] "i"(CONFIG(privileges)),
                         [actual] "i"(VP0(actual)), [actual_high] "i"(VP0(actual) + 4),
                         [expected] "i"(VP0(expected)), [missing_leaf] "i"(VP0(missing_leaf)),
                         [status] "i"(VP0(status)), [step] "i"(VP0(step)),
                         [missing] "i"(FEATURE_MISSING), [complete] "i"(COMPLETE),
                         [failed] "i"(CHECK_FAILED), [msr] "i"(TPR_MSR),
                         [apic] "i"(APIC_BASE + APIC_TPR), [port] "i"(TLFS_EXIT_PORT));
}

/* Entered in real mode. CS starts at the hypercall page. DS and SS start at TLFS_STATE_BASE. */
__attribute__((used, naked, no_stack_protector, section("tlfs_state_code16")))
static void guest_real(void)
{
    /* Gate on CPUID and enable the hypercall page. A call through the page must raise #UD. */
    __asm__ volatile (".code16\n\t"
                      "mov %[features], %%eax\n\t"
                      "xor %%ecx, %%ecx\n\t"
                      "cpuid\n\t"
                      "mov %c[privileges], %%ecx\n\t"
                      "mov %%eax, %%edx\n\t"
                      "and %%ecx, %%edx\n\t"
                      "cmp %%ecx, %%edx\n\t"
                      "je 1f\n\t"
                      "mov %%eax, %c[actual]\n\t"
                      "mov %%ecx, %c[expected]\n\t"
                      "movl %[features], %c[leaf]\n\t"
                      "movl %[missing], %c[status]\n\t"
                      "jmp 4f\n"
                      "1:\n\t"
                      "mov %[recommendations], %%eax\n\t"
                      "xor %%ecx, %%ecx\n\t"
                      "cpuid\n\t"
                      "cmp %[never], %%ebx\n\t"
                      "jne 2f\n\t"
                      "mov %%ebx, %c[actual]\n\t"
                      "movl %[recommendations], %c[leaf]\n\t"
                      "movl %[ebx], %c[reg]\n\t"
                      "movl %[not_recommended], %c[status]\n\t"
                      "jmp 4f\n"
                      "2:\n\t"
                      "mov %[os_id], %%ecx\n\t"
                      "mov %[os_id_low], %%eax\n\t"
                      "mov %[os_id_high], %%edx\n\t"
                      "wrmsr\n\t"
                      "mov %[hypercall], %%ecx\n\t"
                      "mov %[page], %%eax\n\t"
                      "xor %%edx, %%edx\n\t"
                      "wrmsr\n\t"
                      "rdmsr\n\t"
                      "incl %c[step]\n\t"
                      "test $1, %%al\n\t"
                      "jnz 3f\n\t"
                      "mov %%eax, %c[actual]\n\t"
                      "movl $1, %c[expected]\n\t"
                      "movl %[failed], %c[status]\n\t"
                      "jmp 4f\n"
                      "3:\n\t"
                      "movl %[ud_expected], %c[status]\n\t"
                      /* EDX:EAX holds the input value and EBX:ECX the fast input. */
                      "mov %[control], %%eax\n\t"
                      "xor %%edx, %%edx\n\t"
                      "xor %%ebx, %%ebx\n\t"
                      "mov $1, %%ecx\n\t"
                      "xor %%si, %%si\n\t"
                      "call *%%si\n\t"
                      "mov %%eax, %c[actual]\n\t"
                      "movl %[ud_missing], %c[status]\n"
                      "4:\n\t"
                      "out %%al, %[port]\n\t"
                      "hlt\n\t"
                      ".code64"
                      :: [features] "i"(TLFS_HV_CPUID_FEATURES),
                         [recommendations] "i"(RECOMMENDATIONS), [never] "i"(NEVER_NOTIFY),
                         [privileges] "i"(REAL(CONFIG(privileges))),
                         [actual] "i"(REAL(VP0(actual))), [expected] "i"(REAL(VP0(expected))),
                         [leaf] "i"(REAL(VP0(missing_leaf))),
                         [reg] "i"(REAL(VP0(missing_register))),
                         [status] "i"(REAL(VP0(status))), [step] "i"(REAL(VP0(step))),
                         [missing] "i"(FEATURE_MISSING), [not_recommended] "i"(NOT_RECOMMENDED),
                         [failed] "i"(CHECK_FAILED), [ebx] "i"(EBX),
                         [ud_expected] "i"(UD_EXPECTED), [ud_missing] "i"(UD_MISSING),
                         [os_id] "i"(TLFS_HV_MSR_GUEST_OS_ID),
                         [os_id_low] "i"((uint32_t)OS_ID), [os_id_high] "i"(OS_ID >> 32),
                         [hypercall] "i"(HYPERCALL), [page] "i"(SCRATCH(0) | ENABLE),
                         [control] "i"(CALL_SPIN_WAIT | CALL_FAST), [port] "i"(TLFS_EXIT_PORT));
}

/* Copied into guest RAM. Keep all code and data references local or guest relative. */
__attribute__((used, noinline, no_stack_protector, section("tlfs_state_code")))
static void guest_state(uint32_t vp)
{
    struct tlfs_state_data *data = (void *)(uintptr_t)TLFS_STATE_DATA;
    struct tlfs_state *state = &data->vp[vp];
    /* Exception and interrupt handlers find the state of this VP through GS. */
    wrmsr(GS_BASE, (uintptr_t)state);
    uint32_t eax, ebx, edx;
    cpuid(TLFS_HV_CPUID_FEATURES, &eax, &ebx, &edx);
    if ((eax & data->privileges) != data->privileges)
        MISSING(FEATURE_MISSING, TLFS_HV_CPUID_FEATURES, EAX, data->privileges, eax);
    if ((ebx & data->call_privileges) != data->call_privileges)
        MISSING(FEATURE_MISSING, TLFS_HV_CPUID_FEATURES, EBX, data->call_privileges, ebx);
    if ((edx & data->features) != data->features)
        MISSING(FEATURE_MISSING, TLFS_HV_CPUID_FEATURES, EDX, data->features, edx);
    if (data->hypercalls) {
        cpuid(RECOMMENDATIONS, &eax, &ebx, &edx);
        if ((data->hypercalls & TLFS_CALL_FLUSH) && !(eax & (LOCAL_FLUSH | REMOTE_FLUSH)))
            MISSING(NOT_RECOMMENDED, RECOMMENDATIONS, EAX, LOCAL_FLUSH | REMOTE_FLUSH, eax);
        if ((data->hypercalls & TLFS_CALL_SPIN_WAIT) && ebx == NEVER_NOTIFY)
            MISSING(NOT_RECOMMENDED, RECOMMENDATIONS, EBX, NEVER_NOTIFY, ebx);
        if ((data->hypercalls & TLFS_CALL_CLUSTER_IPI) && !(eax & CLUSTER_IPI))
            MISSING(NOT_RECOMMENDED, RECOMMENDATIONS, EAX, CLUSTER_IPI, eax);
        if ((data->hypercalls & TLFS_CALL_EX_MASKS) && !(eax & EX_MASKS))
            MISSING(NOT_RECOMMENDED, RECOMMENDATIONS, EAX, EX_MASKS, eax);
    }

    if (data->scenario == TLFS_HYPERCALL_LIFECYCLE) {
        wrmsr(HYPERCALL, SCRATCH(0) | ENABLE);
        CHECK(rdmsr(HYPERCALL) & ENABLE, 0, ==);
        wrmsr(TLFS_HV_MSR_GUEST_OS_ID, OS_ID);
        wrmsr(HYPERCALL, SCRATCH(0) | ENABLE);
        CHECK(rdmsr(HYPERCALL) & ENABLE, ENABLE, ==);
        wrmsr(TLFS_HV_MSR_GUEST_OS_ID, 0);
        CHECK(rdmsr(HYPERCALL) & ENABLE, 0, ==);
    } else if (data->scenario == TLFS_OS_ID_SHARED) {
        if (vp == 0) {
            wrmsr(TLFS_HV_MSR_GUEST_OS_ID, OS_ID);
            CHECK(rdmsr(TLFS_HV_MSR_GUEST_OS_ID), OS_ID, ==);
        } else {
            CHECK(rdmsr(TLFS_HV_MSR_GUEST_OS_ID), OS_ID, ==);
        }
    } else if (data->scenario == TLFS_CLOCK_PROGRESS) {
        uint64_t first = rdmsr(CLOCK), current = first;
        for (unsigned i = 0; i < 8192; ++i) {
            uint64_t next = rdmsr(CLOCK);
            CHECK(next, current, >=);
            current = next;
        }
        CHECK(current, first, >);
    } else if (data->scenario == TLFS_SINT_DEFAULT) {
        for (unsigned i = 0; i < 16; ++i)
            CHECK(rdmsr(SINT0 + i), MASKED, ==);
    } else if (data->scenario == TLFS_TIMER_DEFAULT) {
        for (unsigned i = 0; i < 4; ++i)
            CHECK(rdmsr(STIMER0 + 2 * i), 0, ==);
    } else if (data->scenario == TLFS_CLOCK_READ_ONLY) {
        uint64_t value = rdmsr(CLOCK);
        state->status = GP_EXPECTED;
        wrmsr(CLOCK, value);
        GP_MISSED(value);
    } else if (data->scenario == TLFS_HYPERCALL_SHARED) {
        if (vp == 0) {
            wrmsr(TLFS_HV_MSR_GUEST_OS_ID, OS_ID);
            wrmsr(HYPERCALL, SCRATCH(0) | ENABLE);
        }
        CHECK(rdmsr(HYPERCALL) & (ADDRESS | ENABLE), SCRATCH(0) | ENABLE, ==);
    } else if (data->scenario == TLFS_HYPERCALL_LOCK) {
        wrmsr(TLFS_HV_MSR_GUEST_OS_ID, OS_ID);
        wrmsr(HYPERCALL, SCRATCH(0) | ENABLE | LOCK);
        CHECK(rdmsr(HYPERCALL) & LOCK, LOCK, ==);
        /*
         * The locked value must survive whether the write is ignored or faults.
         * A fault pushes its frame below RSP. Step over the red zone first.
         */
        __asm__ volatile ("lea -128(%%rsp), %%rsp\n\t"
                          "lea 1f(%%rip), %%rsi\n\t"
                          "mov %%rsi, %%gs:%c[resume]\n\t"
                          "wrmsr\n"
                          "1: movq $0, %%gs:%c[resume]\n\t"
                          "lea 128(%%rsp), %%rsp"
                          :: [resume] "i"(FIELD(gp_resume)), "c"(HYPERCALL),
                             "a"((uint32_t)(SCRATCH(1) | ENABLE)), "d"(0)
                          : "rsi", "memory");
        CHECK(rdmsr(HYPERCALL) & (ADDRESS | ENABLE | LOCK), SCRATCH(0) | ENABLE | LOCK, ==);
    } else if (data->scenario == TLFS_SYNIC_DEFAULT) {
        CHECK(rdmsr(SCONTROL), 0, ==);
    } else if (data->scenario == TLFS_SINT_LOCAL) {
        if (vp == 0)
            wrmsr(SINT0 + 1, MASKED | 0x40);
        CHECK(rdmsr(SINT0 + 1), MASKED | (vp == 0 ? 0x40 : 0), ==);
    } else if (data->scenario == TLFS_TIMER_AUTOENABLE || data->scenario == TLFS_TIMER_STOP) {
        wrmsr(STIMER0, TIMER_SINT | PERIODIC | AUTOENABLE);
        wrmsr(COUNT0, UINT64_C(100000000));
        CHECK(rdmsr(STIMER0) & ENABLE, ENABLE, ==);
        wrmsr(COUNT0, 0);
        if (data->scenario == TLFS_TIMER_STOP) {
            CHECK(rdmsr(STIMER0) & ENABLE, 0, ==);
        } else {
            wrmsr(STIMER0, TIMER_SINT | PERIODIC);
            wrmsr(COUNT0, UINT64_C(100000000));
            CHECK(rdmsr(STIMER0) & ENABLE, 0, ==);
        }
    } else if (data->scenario == TLFS_TIMER_ONESHOT || data->scenario == TLFS_TIMER_PERIODIC) {
        struct timer_message *message = (void *)(uintptr_t)(SCRATCH(0) + 256);
        unsigned periodic = data->scenario == TLFS_TIMER_PERIODIC;
        /* Enable the local APIC but keep IF clear to observe messages in RAM. */
        apic_write(APIC_SPURIOUS, 0x1ff);
        wrmsr(SIMP, SCRATCH(0) | ENABLE);
        wrmsr(SINT0 + 1, 0x40);
        wrmsr(SCONTROL, ENABLE);
        uint64_t start = rdmsr(CLOCK), interval = 100000;
        wrmsr(COUNT0, periodic ? interval : start + interval);
        wrmsr(STIMER0, TIMER_SINT | ENABLE | (periodic ? PERIODIC : 0));
        uint64_t previous = start;
        for (unsigned n = 0; n < 1 + periodic; ++n) {
            for (unsigned i = 0; i < 1000000 && !message->type; ++i) {
                if (rdmsr(CLOCK) - start >= 5000000)
                    break;
                __asm__ volatile ("pause" ::: "memory");
            }
            CHECK(message->type, TIMER_MESSAGE, ==);
            CHECK(message->timer, 0, ==);
            CHECK(message->expiration, previous, >);
            if (!periodic)
                CHECK(message->expiration, start + interval, ==);
            CHECK(message->delivery, message->expiration, >=);
            previous = message->expiration;
            message->type = 0;
            wrmsr(EOM, 0);
        }
        CHECK(rdmsr(STIMER0) & ENABLE, periodic ? ENABLE : 0, ==);
        wrmsr(COUNT0, 0);
    } else if (data->scenario == TLFS_REFERENCE_TSC) {
        struct reference_page *page = (void *)(uintptr_t)SCRATCH(0);
        wrmsr(TSC_PAGE, SCRATCH(0) | ENABLE);
        unsigned stable = 0;
        for (unsigned i = 0; i < 256; ++i) {
            uint64_t before = rdmsr(CLOCK);
            uint32_t sequence = page->sequence;
            if (!sequence) {
                state->status = CLOCK_UNAVAILABLE;
                goto done;
            }
            uint64_t scale = page->scale;
            int64_t offset = page->offset;
            uint32_t lo, hi;
            __asm__ volatile ("lfence; rdtsc; lfence" : "=a"(lo), "=d"(hi) :: "memory");
            uint64_t tsc = ((uint64_t)hi << 32) | lo;
            uint64_t after = rdmsr(CLOCK);
            if (sequence != page->sequence)
                continue;
            uint64_t reference = (uint64_t)(((__uint128_t)tsc * scale) >> 64) + offset;
            CHECK(reference, before, >=);
            CHECK(reference, after, <=);
            stable = 1;
            break;
        }
        CHECK(stable, 1, ==);
    } else if (data->scenario == TLFS_SPIN_WAIT) {
        ENABLE_HYPERCALLS();
        CHECK(hypercall(CALL_SPIN_WAIT | CALL_FAST, 1, 0) & 0xffff, 0, ==);
    } else if (data->scenario == TLFS_FLUSH_SPACE || data->scenario == TLFS_FLUSH_LIST ||
               data->scenario == TLFS_FLUSH_SPACE_EX || data->scenario == TLFS_FLUSH_LIST_EX ||
               data->scenario == TLFS_INPUT_RESUME) {
        volatile uint64_t *pte = (void *)(uintptr_t)TLFS_STATE_PT;
        volatile uint64_t *input = (void *)(uintptr_t)SCRATCH(1);
        unsigned ex = data->scenario == TLFS_FLUSH_SPACE_EX ||
                      data->scenario == TLFS_FLUSH_LIST_EX;
        unsigned list = data->scenario != TLFS_FLUSH_SPACE && data->scenario != TLFS_FLUSH_SPACE_EX;
        /* A rep start index of one leaves the first list element to an earlier call. */
        unsigned first = data->scenario == TLFS_INPUT_RESUME;
        ENABLE_HYPERCALLS();
        for (unsigned i = 0; i < 4; ++i)
            *(volatile uint64_t *)(uintptr_t)SCRATCH(2 + i) = MARKER(i);
        for (unsigned i = 0; i < 2; ++i) {
            pte[i] = SCRATCH(2 + i) | 3;
            CHECK(*(volatile uint64_t *)(uintptr_t)(FLUSH_VA + i * TLFS_STATE_PAGE), MARKER(i), ==);
        }
        /* The old translations may stay cached until the flush returns. */
        for (unsigned i = 0; i < 2; ++i)
            pte[i] = SCRATCH(4 + i) | 3;
        /* The address space and flags precede the processor mask or sparse VP set of VP0. */
        unsigned n = 0;
        input[n++] = TLFS_STATE_BASE;
        input[n++] = 0;
        if (ex) {
            input[n++] = SET_SPARSE;
            input[n++] = 1;
        }
        input[n++] = 1;
        input[n++] = FLUSH_VA;
        input[n++] = FLUSH_VA + TLFS_STATE_PAGE;
        uint64_t control = list ? CALL_FLUSH_LIST : CALL_FLUSH_SPACE;
        if (ex)
            control = (list ? CALL_FLUSH_LIST_EX : CALL_FLUSH_SPACE_EX) | CALL_VARIABLE(1);
        if (list)
            control |= CALL_REPS(2) | CALL_START(first);
        uint64_t result = hypercall(control, SCRATCH(1), 0);
        CHECK(result & 0xffff, 0, ==);
        if (list)
            CHECK(REPS_COMPLETE(result), 2, ==);
        for (unsigned i = first; i < 2; ++i)
            CHECK(*(volatile uint64_t *)(uintptr_t)(FLUSH_VA + i * TLFS_STATE_PAGE),
                  MARKER(2 + i), ==);
    } else if (data->scenario == TLFS_SYNIC_VERSION) {
        CHECK(rdmsr(SVERSION) & UINT32_MAX, 1, ==);
    } else if (data->scenario == TLFS_SYNIC_VERSION_READ_ONLY) {
        uint64_t version = rdmsr(SVERSION);
        state->status = GP_EXPECTED;
        wrmsr(SVERSION, version);
        GP_MISSED(version);
    } else if (data->scenario == TLFS_SYNIC_PAGE_DEFAULT) {
        CHECK(rdmsr(SIEFP), 0, ==);
        CHECK(rdmsr(SIMP), 0, ==);
    } else if (data->scenario == TLFS_SYNIC_PAGE_LOCAL) {
        if (vp == 0) {
            wrmsr(SIEFP, SCRATCH(0) | ENABLE);
            wrmsr(SIMP, SCRATCH(1) | ENABLE);
        }
        CHECK(rdmsr(SIEFP), vp == 0 ? SCRATCH(0) | ENABLE : 0, ==);
        CHECK(rdmsr(SIMP), vp == 0 ? SCRATCH(1) | ENABLE : 0, ==);
    } else if (data->scenario == TLFS_EOM_READ) {
        CHECK(rdmsr(EOM), 0, ==);
        wrmsr(EOM, 0);
        CHECK(rdmsr(EOM), 0, ==);
    } else if (data->scenario == TLFS_TIMER_DIRECT) {
        apic_write(APIC_SPURIOUS, 0x1ff);
        wrmsr(SIMP, SCRATCH(0) | ENABLE);
        wrmsr(SCONTROL, ENABLE);
        uint64_t deadline = rdmsr(CLOCK) + TIMER_INTERVAL;
        wrmsr(COUNT0, deadline);
        wrmsr(STIMER0, DIRECT | ((uint64_t)TLFS_STATE_VECTOR << 4) | ENABLE);
        wait_interrupt(deadline + TIMER_TIMEOUT);
        CHECK(state->interrupts, 1, ==);
        CHECK(state->interrupt_time, deadline, >=);
        for (unsigned i = 0; i < 16; ++i)
            CHECK(*(volatile uint32_t *)(uintptr_t)(SCRATCH(0) + 256 * i), 0, ==);
    } else if (data->scenario == TLFS_SINT_AUTO_EOI) {
        struct timer_message *message = (void *)(uintptr_t)(SCRATCH(0) + 256);
        apic_write(APIC_SPURIOUS, 0x1ff);
        wrmsr(SIMP, SCRATCH(0) | ENABLE);
        wrmsr(SCONTROL, ENABLE);
        /* The first delivery without AutoEOI shows that the vector enters service. */
        for (unsigned automatic = 0; automatic < 2; ++automatic) {
            wrmsr(SINT0 + 1, TLFS_STATE_VECTOR | (automatic ? AUTO_EOI : 0));
            state->interrupts = 0;
            uint64_t deadline = rdmsr(CLOCK) + TIMER_INTERVAL;
            wrmsr(COUNT0, deadline);
            wrmsr(STIMER0, TIMER_SINT | ENABLE);
            wait_interrupt(deadline + TIMER_TIMEOUT);
            CHECK(state->interrupts, 1, ==);
            CHECK(message->type, TIMER_MESSAGE, ==);
            CHECK(state->in_service & IN_SERVICE, automatic ? 0 : IN_SERVICE, ==);
            message->type = 0;
            wrmsr(EOM, 0);
        }
    } else if (data->scenario == TLFS_EOI_WRITE_ONLY) {
        /* A working TPR alias shows that the APIC MSRs are reachable. */
        wrmsr(TPR_MSR, 0x20);
        CHECK(rdmsr(TPR_MSR), 0x20, ==);
        wrmsr(TPR_MSR, 0);
        state->status = GP_EXPECTED;
        uint64_t value = rdmsr(EOI_MSR);
        GP_MISSED(value);
    } else if (data->scenario == TLFS_VP_RUNTIME) {
        uint64_t deadline = rdmsr(CLOCK) + RUNTIME_TIMEOUT;
        uint64_t first = rdmsr(VP_RUNTIME), current = first;
        for (unsigned samples = 0; samples < 1024 || current == first; ++samples) {
            uint64_t next = rdmsr(VP_RUNTIME);
            CHECK(next, current, >=);
            current = next;
            if (rdmsr(CLOCK) >= deadline)
                break;
        }
        CHECK(current, first, >);
    } else if (data->scenario == TLFS_TSC_PAGE_CONTROL) {
        CHECK(rdmsr(TSC_PAGE), 0, ==);
        wrmsr(TSC_PAGE, SCRATCH(0) | ENABLE);
        CHECK(rdmsr(TSC_PAGE), SCRATCH(0) | ENABLE, ==);
        wrmsr(TSC_PAGE, SCRATCH(0));
        CHECK(rdmsr(TSC_PAGE), SCRATCH(0), ==);
    } else if (data->scenario == TLFS_INPUT_RESERVED) {
        /* Each call is valid apart from one reserved bit of the input value. */
        ENABLE_HYPERCALLS();
        flush_header(SCRATCH(1));
        CHECK(hypercall(CALL_FLUSH_SPACE | UINT64_C(1) << 63, SCRATCH(1), 0) & 0xffff,
              INVALID_INPUT, ==);
        CHECK(hypercall(CALL_FLUSH_SPACE | UINT64_C(1) << 45, SCRATCH(1), 0) & 0xffff,
              INVALID_INPUT, ==);
    } else if (data->scenario == TLFS_INPUT_CODE) {
        ENABLE_HYPERCALLS();
        CHECK(hypercall(CALL_UNASSIGNED, SCRATCH(1), 0) & 0xffff, INVALID_CODE, ==);
    } else if (data->scenario == TLFS_INPUT_SIMPLE_REPS ||
               data->scenario == TLFS_INPUT_VARIABLE_HEADER) {
        unsigned reps = data->scenario == TLFS_INPUT_SIMPLE_REPS;
        ENABLE_HYPERCALLS();
        flush_header(SCRATCH(1));
        uint64_t control = CALL_FLUSH_SPACE | (reps ? CALL_REPS(1) : CALL_VARIABLE(1));
        CHECK(hypercall(control, SCRATCH(1), 0) & 0xffff, INVALID_INPUT, ==);
    } else if (data->scenario == TLFS_INPUT_ZERO_REPS ||
               data->scenario == TLFS_INPUT_START_INDEX) {
        volatile uint64_t *list = (void *)(uintptr_t)(SCRATCH(1) + 24);
        unsigned count = data->scenario == TLFS_INPUT_START_INDEX ? 2 : 0;
        ENABLE_HYPERCALLS();
        flush_header(SCRATCH(1));
        list[0] = FLUSH_VA;
        list[1] = FLUSH_VA + TLFS_STATE_PAGE;
        uint64_t control = CALL_FLUSH_LIST | CALL_REPS(count) | CALL_START(count);
        CHECK(hypercall(control, SCRATCH(1), 0) & 0xffff, INVALID_INPUT, ==);
    } else if (data->scenario == TLFS_INPUT_ALIGNMENT) {
        ENABLE_HYPERCALLS();
        flush_header(SCRATCH(1) + 4);
        CHECK(hypercall(CALL_FLUSH_SPACE, SCRATCH(1) + 4, 0) & 0xffff, INVALID_ALIGNMENT, ==);
    } else if (data->scenario == TLFS_INPUT_PAGE_SPAN) {
        /* The header and the first GVA end the page. The second GVA starts the next page. */
        uint64_t address = SCRATCH(2) - 32;
        volatile uint64_t *list = (void *)(uintptr_t)(address + 24);
        ENABLE_HYPERCALLS();
        flush_header(address);
        list[0] = FLUSH_VA;
        list[1] = FLUSH_VA + TLFS_STATE_PAGE;
        CHECK(hypercall(CALL_FLUSH_LIST | CALL_REPS(2), address, 0) & 0xffff,
              INVALID_ALIGNMENT, ==);
    } else if (data->scenario == TLFS_INPUT_GPA_RANGE) {
        ENABLE_HYPERCALLS();
        CHECK(hypercall(CALL_FLUSH_SPACE, GPA_LIMIT, 0) & 0xffff, INVALID_ALIGNMENT, ==);
    } else if (data->scenario == TLFS_HYPERCALL_USER) {
        register uint64_t output __asm__("r8") = 0;
        ENABLE_HYPERCALLS();
        state->status = UD_EXPECTED;
        /*
         * Load a TSS whose RSP0 lies below this frame and its red zone, then enter
         * user mode with IOPL 3. The hypercall must raise #UD. If it returns, the
         * user mode code reports the result through the exit port.
         */
        __asm__ volatile ("lea -256(%%rsp), %%rax\n\t"
                          "mov %%rax, %c[rsp0]\n\t"
                          "mov %[tss], %%ax\n\t"
                          "ltr %%ax\n\t"
                          "lea -128(%%rsp), %%rsp\n\t"
                          "pushq %[ss]\n\t"
                          "pushq %[stack]\n\t"
                          "pushq %[flags]\n\t"
                          "pushq %[cs]\n\t"
                          "lea 1f(%%rip), %%rax\n\t"
                          "push %%rax\n\t"
                          "iretq\n"
                          "1:\n\t"
                          "call *%[page]\n\t"
                          "mov %%rax, %%gs:%c[actual]\n\t"
                          "movl %[missing], %%gs:%c[status]\n\t"
                          "out %%al, %[port]\n\t"
                          "hlt"
                          :: [rsp0] "i"(TLFS_STATE_TSS + 4), [tss] "i"(TSS_SELECTOR),
                             [ss] "i"(USER_DATA | 3), [stack] "i"(SCRATCH(5) + TLFS_STATE_PAGE),
                             [flags] "i"(IOPL3 | 2), [cs] "i"(USER_CODE | 3),
                             [page] "r"(SCRATCH(0)), "c"(CALL_SPIN_WAIT | CALL_FAST), "d"(1),
                             "r"(output), [actual] "i"(FIELD(actual)),
                             [missing] "i"(UD_MISSING), [status] "i"(FIELD(status)),
                             [port] "i"(TLFS_EXIT_PORT)
                          : "rax", "memory");
        goto done;
    } else if (data->scenario == TLFS_IPI_SELF) {
        ENABLE_HYPERCALLS();
        apic_write(APIC_SPURIOUS, 0x1ff);
        CHECK(hypercall(CALL_CLUSTER_IPI | CALL_FAST, TLFS_STATE_VECTOR, 1) & 0xffff, 0, ==);
        wait_interrupt(rdmsr(CLOCK) + TIMER_TIMEOUT);
        CHECK(state->interrupts, 1, ==);
    } else if (data->scenario == TLFS_IPI_REMOTE || data->scenario == TLFS_IPI_EX_SPARSE ||
               data->scenario == TLFS_IPI_EX_ALL) {
        unsigned all = data->scenario == TLFS_IPI_EX_ALL;
        if (vp == 0)
            ENABLE_HYPERCALLS();
        apic_write(APIC_SPURIOUS, 0x1ff);
        /* Both local APICs accept fixed interrupts before VP0 sends the vector. */
        yield();
        if (vp == 0) {
            volatile uint64_t *input = (void *)(uintptr_t)SCRATCH(1);
            uint64_t result;
            if (data->scenario == TLFS_IPI_REMOTE) {
                result = hypercall(CALL_CLUSTER_IPI | CALL_FAST, TLFS_STATE_VECTOR, 2);
            } else {
                /* The vector precedes a sparse set of VP1 or the set of all VPs. */
                input[0] = TLFS_STATE_VECTOR;
                input[1] = all ? SET_ALL : SET_SPARSE;
                input[2] = all ? 0 : 1;
                input[3] = 2;
                result = hypercall(CALL_CLUSTER_IPI_EX | CALL_VARIABLE(all ? 0 : 1),
                                   SCRATCH(1), 0);
            }
            CHECK(result & 0xffff, 0, ==);
        }
        /* VP0 waits briefly to catch a vector that it did not target. */
        unsigned target = all || vp == 1;
        wait_interrupt(rdmsr(CLOCK) + (target ? TIMER_TIMEOUT : TIMER_INTERVAL));
        CHECK(state->interrupts, target, ==);
    } else if (data->scenario == TLFS_IPI_VECTOR) {
        ENABLE_HYPERCALLS();
        CHECK(hypercall(CALL_CLUSTER_IPI | CALL_FAST, 0x0f, 1) & 0xffff, INVALID_PARAMETER, ==);
    } else if (data->scenario == TLFS_IPI_RESERVED) {
        volatile uint64_t *input = (void *)(uintptr_t)SCRATCH(1);
        ENABLE_HYPERCALLS();
        /* Byte 5 is reserved and follows the vector and the target VTL. */
        input[0] = TLFS_STATE_VECTOR | UINT64_C(1) << 40;
        input[1] = 1;
        CHECK(hypercall(CALL_CLUSTER_IPI, SCRATCH(1), 0) & 0xffff, INVALID_PARAMETER, ==);
    } else if (data->scenario == TLFS_IPI_EX_FORMAT) {
        volatile uint64_t *input = (void *)(uintptr_t)SCRATCH(1);
        ENABLE_HYPERCALLS();
        /* TLFS 6.0b defines VP set formats 0 and 1 only. */
        input[0] = TLFS_STATE_VECTOR;
        input[1] = 2;
        input[2] = 0;
        CHECK(hypercall(CALL_CLUSTER_IPI_EX, SCRATCH(1), 0) & 0xffff, INVALID_PARAMETER, ==);
    } else if (data->scenario == TLFS_POST_MESSAGE) {
        volatile uint32_t *input = (void *)(uintptr_t)SCRATCH(1);
        ENABLE_HYPERCALLS();
        /* Connection ID and padding, then a valid message type and payload size. */
        input[0] = UNKNOWN_CONNECTION;
        input[1] = 0;
        input[2] = 1;
        input[3] = 8;
        CHECK(hypercall(CALL_POST_MESSAGE, SCRATCH(1), 0) & 0xffff, INVALID_CONNECTION, ==);
    } else if (data->scenario == TLFS_SIGNAL_EVENT) {
        ENABLE_HYPERCALLS();
        CHECK(hypercall(CALL_SIGNAL_EVENT | CALL_FAST, UNKNOWN_CONNECTION, 0) & 0xffff,
              INVALID_CONNECTION, ==);
    } else if (data->scenario == TLFS_CRASH_PARAMETERS) {
        for (unsigned i = 0; i < TLFS_HV_CRASH_PARAMETERS; ++i)
            wrmsr(TLFS_HV_MSR_CRASH_P0 + i, CRASH_PARAMETER(i));
        for (unsigned i = 0; i < TLFS_HV_CRASH_PARAMETERS; ++i)
            CHECK(rdmsr(TLFS_HV_MSR_CRASH_P0 + i), CRASH_PARAMETER(i), ==);
    } else if (data->scenario == TLFS_CRASH_CONTROL || data->scenario == TLFS_CRASH_NOTIFY) {
        CHECK(rdmsr(TLFS_HV_MSR_CRASH_CTL) & TLFS_HV_CRASH_NOTIFY, TLFS_HV_CRASH_NOTIFY, ==);
        if (data->scenario == TLFS_CRASH_NOTIFY) {
            for (unsigned i = 0; i < TLFS_HV_CRASH_PARAMETERS; ++i)
                wrmsr(TLFS_HV_MSR_CRASH_P0 + i, CRASH_PARAMETER(i));
            wrmsr(TLFS_HV_MSR_CRASH_CTL, TLFS_HV_CRASH_NOTIFY);
            CHECK(state->crash_notifications, 1, ==);
            for (unsigned i = 0; i < TLFS_HV_CRASH_PARAMETERS; ++i)
                CHECK(state->crash[i], CRASH_PARAMETER(i), ==);
        }
    } else if (data->scenario == TLFS_GUEST_IDLE) {
        apic_write(APIC_SPURIOUS, 0x1ff);
        wrmsr(SIMP, SCRATCH(0) | ENABLE);
        wrmsr(SINT0 + 1, TLFS_STATE_VECTOR);
        wrmsr(SCONTROL, ENABLE);
        uint64_t deadline = rdmsr(CLOCK) + TIMER_INTERVAL;
        wrmsr(COUNT0, deadline);
        wrmsr(STIMER0, TIMER_SINT | ENABLE);
        /* IF is clear. The timer interrupt must still end the idle state and stay pending. */
        rdmsr(GUEST_IDLE);
        uint64_t woken = rdmsr(CLOCK);
        CHECK(woken, deadline, >=);
        CHECK(state->interrupts, 0, ==);
        wait_interrupt(woken + TIMER_TIMEOUT);
        CHECK(state->interrupts, 1, ==);
    } else {
        goto done;
    }
    state->status = COMPLETE;
done:
    __asm__ volatile ("outb %%al, %0; hlt" :: "i"(TLFS_EXIT_PORT) : "memory");
}

#pragma GCC pop_options

static void gate64(uint64_t *idt, unsigned vector, uint64_t handler)
{
    idt[2 * vector] = (handler & 0xffff) | ((uint64_t)KERNEL_CODE << 16) | (UINT64_C(0x8e) << 40) |
                      ((handler >> 16 & 0xffff) << 48);
    idt[2 * vector + 1] = handler >> 32;
}

static struct tlfs_state *vp_state(void *memory, unsigned vp)
{
    struct tlfs_state_data *data = (void *)((uint8_t *)memory + TLFS_STATE_DATA - TLFS_STATE_BASE);
    return &data->vp[vp];
}

test_result_t tlfs_prepare_state(void *memory, const struct tlfs_state_setup *setup,
                                 struct tlfs_state_entry entry[TLFS_STATE_VPS])
{
    if (setup->scenario == TLFS_PROGRAM)
        return tlfs_prepare_program(memory, setup, entry);
    enum { STATE, GP, IRQ, PROTECTED, REAL_MODE, SECTIONS };
    const uint8_t *start[] = {__start_tlfs_state_code, __start_tlfs_state_gp,
                              __start_tlfs_state_irq, __start_tlfs_state_code32,
                              __start_tlfs_state_code16};
    const uint8_t *stop[] = {__stop_tlfs_state_code, __stop_tlfs_state_gp,
                             __stop_tlfs_state_irq, __stop_tlfs_state_code32,
                             __stop_tlfs_state_code16};
    uint64_t address[SECTIONS], next = TLFS_STATE_CODE;
    for (unsigned i = 0; i < SECTIONS; ++i) {
        address[i] = next;
        next = (next + (uint64_t)(stop[i] - start[i]) + 15) & ~UINT64_C(15);
    }
    /* Exception stubs report their vector. The spurious interrupt stub only returns. */
    uint64_t stubs = next, spurious = stubs + 32 * 8;
    if (spurious + 8 > TLFS_STATE_CODE + TLFS_STATE_CODE_SIZE) {
        fprintf(stderr, "TLFS state guest code is too large: %" PRIu64 " bytes\n",
                spurious + 8 - TLFS_STATE_CODE);
        return TEST_INFRA;
    }
    uint8_t *base = memory;
    for (unsigned i = 0; i < SECTIONS; ++i)
        memcpy(base + address[i] - TLFS_STATE_BASE, start[i], (size_t)(stop[i] - start[i]));
    for (unsigned vector = 0; vector < 32; ++vector) {
        /* These encodings do not depend on the processor mode. */
        const uint8_t fault[] = {0xb0, (uint8_t)vector, 0xe6, TLFS_STATE_FAULT_PORT, 0xf4};
        const uint8_t gp[] = {0xe6, TLFS_STATE_GP_PORT, 0xf4};
        uint8_t *stub = base + stubs + 8 * vector - TLFS_STATE_BASE;
        if (vector == 13)
            memcpy(stub, gp, sizeof(gp));
        else
            memcpy(stub, fault, sizeof(fault));
    }
    const uint8_t iretq[] = {0x48, 0xcf};
    memcpy(base + spurious - TLFS_STATE_BASE, iretq, sizeof(iretq));

    uint64_t *idt = (void *)(base + TLFS_STATE_IDT - TLFS_STATE_BASE);
    uint64_t *idt32 = (void *)(base + TLFS_STATE_IDT32 - TLFS_STATE_BASE);
    uint32_t *ivt = (void *)(base + TLFS_STATE_IVT - TLFS_STATE_BASE);
    for (unsigned vector = 0; vector < 32; ++vector) {
        uint64_t handler = stubs + 8 * vector;
        gate64(idt, vector, vector == 13 ? address[GP] : handler);
        idt32[vector] = (handler & 0xffff) | ((uint64_t)PROTECTED_CODE << 16) |
                        (UINT64_C(0x8e) << 40) | ((handler >> 16 & 0xffff) << 48);
        ivt[vector] = (uint32_t)(handler & 0xf) | (uint32_t)(handler >> 4) << 16;
    }
    gate64(idt, TLFS_STATE_VECTOR, address[IRQ]);
    gate64(idt, 0xff, spurious);
    uint64_t *gdt = (void *)(base + TLFS_STATE_GDT - TLFS_STATE_BASE);
    gdt[KERNEL_CODE / 8] = UINT64_C(0x00af9b000000ffff);
    gdt[KERNEL_DATA / 8] = UINT64_C(0x00cf93000000ffff);
    gdt[PROTECTED_CODE / 8] = UINT64_C(0x00cf9b000000ffff);
    gdt[USER_CODE / 8] = UINT64_C(0x00affb000000ffff);
    gdt[USER_DATA / 8] = UINT64_C(0x00cff3000000ffff);
    /* An available 64 bit TSS without an I/O permission bitmap. The guest sets RSP0. */
    uint64_t tss = TLFS_STATE_TSS;
    gdt[TSS_SELECTOR / 8] = TSS_LIMIT | (tss & 0xffffff) << 16 | UINT64_C(0x89) << 40 |
                            (tss >> 24 & 0xff) << 56;
    gdt[TSS_SELECTOR / 8 + 1] = tss >> 32;
    uint8_t *segment = base + TLFS_STATE_TSS - TLFS_STATE_BASE;
    memset(segment, 0, TSS_LIMIT + 1);
    segment[102] = TSS_LIMIT + 1;

    uint64_t *pml4 = memory, *pdpt = pml4 + 512, *pd = pdpt + 512;
    uint64_t *apic = (void *)(base + 4 * TLFS_STATE_PAGE);
    uint64_t user = setup->user ? 4 : 0;
    pml4[0] = (TLFS_STATE_BASE + TLFS_STATE_PAGE) | 3 | user;
    pdpt[0] = (TLFS_STATE_BASE + 2 * TLFS_STATE_PAGE) | 3 | user;
    pdpt[APIC_BASE >> 30] = (TLFS_STATE_BASE + 4 * TLFS_STATE_PAGE) | 3;
    pd[0] = 0x83 | user;
    pd[FLUSH_VA >> 21] = TLFS_STATE_PT | 3;
    apic[(APIC_BASE >> 21) & 511] = APIC_BASE | 0x9b;

    struct tlfs_state_data *data = (void *)(base + TLFS_STATE_DATA - TLFS_STATE_BASE);
    memset(data, 0, sizeof(*data));
    data->scenario = setup->scenario;
    data->privileges = setup->privileges;
    data->call_privileges = setup->call_privileges;
    data->features = setup->features;
    data->hypercalls = setup->hypercalls;

    for (unsigned vp = 0; vp < TLFS_STATE_VPS; ++vp) {
        entry[vp] = (struct tlfs_state_entry){
            .rip = address[STATE], .rsp = TLFS_STATE_STACK - vp * TLFS_STATE_STACK_SIZE - 8,
            .rdi = vp, .cr0 = 0x80010033, .cr3 = TLFS_STATE_BASE, .cr4 = 0x20, .efer = 0x500,
            .gdt = TLFS_STATE_GDT, .idt = TLFS_STATE_IDT, .gdt_limit = GDT_ENTRIES * 8 - 1,
            .idt_limit = 256 * 16 - 1, .code = KERNEL_CODE, .data = KERNEL_DATA,
            .mode = TLFS_STATE_LONG,
        };
    }
    if (setup->mode == TLFS_STATE_PROTECTED) {
        entry[0].rip = address[PROTECTED];
        entry[0].cr0 = 0x33;
        entry[0].cr3 = entry[0].cr4 = entry[0].efer = 0;
        entry[0].idt = TLFS_STATE_IDT32;
        entry[0].idt_limit = 32 * 8 - 1;
        entry[0].code = PROTECTED_CODE;
        entry[0].mode = TLFS_STATE_PROTECTED;
    } else if (setup->mode == TLFS_STATE_REAL) {
        entry[0].rip = address[REAL_MODE] - SCRATCH(0);
        entry[0].rsp = REAL(entry[0].rsp);
        entry[0].cr0 = 0x10;
        entry[0].cr3 = entry[0].cr4 = entry[0].efer = 0;
        entry[0].idt = TLFS_STATE_IVT;
        entry[0].idt_limit = 32 * 4 - 1;
        entry[0].code = SCRATCH(0) >> 4;
        entry[0].data = TLFS_STATE_BASE >> 4;
        entry[0].mode = TLFS_STATE_REAL;
    }
    return TEST_PASS;
}

static test_result_t finish_state(void *memory, unsigned vp, unsigned port, uint8_t value)
{
    static const char *const registers[] = {"EAX", "EBX", "ECX", "EDX"};
    struct tlfs_state *state = vp_state(memory, vp);
    if (port == TLFS_STATE_GP_PORT && state->status == GP_EXPECTED)
        return TEST_PASS;
    if (port == TLFS_STATE_FAULT_PORT && value == UD_VECTOR && state->status == UD_EXPECTED)
        return TEST_PASS;
    if (port == TLFS_STATE_GP_PORT)
        TFAIL("unexpected TLFS guest #GP on VP%u after check %u", vp, state->step);
    if (port == TLFS_STATE_FAULT_PORT)
        TFAIL("unexpected TLFS guest exception %u on VP%u after check %u", value, vp, state->step);
    if (port != TLFS_EXIT_PORT)
        TINFRA("unexpected TLFS guest I/O port 0x%x", port);
    const char *reg = registers[state->missing_register & 3];
    switch (state->status) {
    case COMPLETE:
        return TEST_PASS;
    case FEATURE_MISSING:
        TSKIP("CPUID 0x%x %s=0x%" PRIx64 " lacks 0x%" PRIx64,
              state->missing_leaf, reg, state->actual, state->expected);
    case NOT_RECOMMENDED:
        TSKIP("CPUID 0x%x %s=0x%" PRIx64 " does not recommend the hypercall",
              state->missing_leaf, reg, state->actual);
    case CLOCK_UNAVAILABLE:
        TSKIP("reference TSC sequence is zero, use the reference counter MSR");
    case GP_MISSING:
        TFAIL("VP%u check %u: expected #GP, the access completed with 0x%" PRIx64,
              vp, state->step, state->actual);
    case UD_MISSING:
        TFAIL("VP%u check %u: expected #UD, the hypercall returned 0x%" PRIx64,
              vp, state->step, state->actual);
    case CHECK_FAILED:
        TFAIL("VP%u check %u: actual=0x%" PRIx64 " expected=0x%" PRIx64,
              vp, state->step, state->actual, state->expected);
    default:
        TINFRA("TLFS guest exited without a result: status=%u", state->status);
    }
}

test_result_t tlfs_schedule_state(void *memory, unsigned vps, tlfs_state_run run, void *context)
{
    bool done[TLFS_STATE_VPS] = {false};
    unsigned remaining = vps;
    for (unsigned round = 0; remaining; ++round) {
        if (round == 16)
            TINFRA("TLFS guest VPs did not finish within %u rounds", round);
        for (unsigned vp = 0; vp < vps; ++vp) {
            unsigned port = 0;
            uint8_t value = 0;
            if (done[vp])
                continue;
            test_result_t result = run(context, vp, &port, &value);
            if (result == TEST_PASS && port == TLFS_STATE_YIELD_PORT)
                continue;
            if (result == TEST_PASS)
                result = finish_state(memory, vp, port, value);
            if (result != TEST_PASS)
                return result;
            done[vp] = true;
            --remaining;
        }
    }
    return TEST_PASS;
}

void tlfs_report_crash(void *memory, unsigned vp,
                       const uint64_t parameters[TLFS_HV_CRASH_PARAMETERS])
{
    struct tlfs_state *state = vp_state(memory, vp);
    memcpy(state->crash, parameters, sizeof(state->crash));
    ++state->crash_notifications;
}

test_result_t tlfs_run_state(enum tlfs_state_case scenario)
{
    struct tlfs_state_setup setup = {.scenario = scenario, .vps = 1};
    switch (scenario) {
    case TLFS_OS_ID_SHARED:
    case TLFS_HYPERCALL_SHARED:
        setup.vps = 2;
        __attribute__((fallthrough));
    case TLFS_HYPERCALL_LIFECYCLE:
    case TLFS_INPUT_CODE:
        setup.privileges = TLFS_HV_ACCESS_HYPERCALL;
        break;
    case TLFS_HYPERCALL_LOCK:
        setup.privileges = TLFS_HV_ACCESS_HYPERCALL;
        setup.features = TLFS_FEATURE_HYPERCALL_LOCK;
        break;
    case TLFS_HYPERCALL_REAL_MODE:
        setup.mode = TLFS_STATE_REAL;
        setup.privileges = TLFS_HV_ACCESS_HYPERCALL;
        setup.hypercalls = TLFS_CALL_SPIN_WAIT;
        break;
    case TLFS_HYPERCALL_USER:
        setup.user = true;
        __attribute__((fallthrough));
    case TLFS_SPIN_WAIT:
        setup.privileges = TLFS_HV_ACCESS_HYPERCALL;
        setup.hypercalls = TLFS_CALL_SPIN_WAIT;
        break;
    case TLFS_FLUSH_SPACE_EX:
    case TLFS_FLUSH_LIST_EX:
        setup.hypercalls = TLFS_CALL_EX_MASKS;
        __attribute__((fallthrough));
    case TLFS_FLUSH_SPACE:
    case TLFS_FLUSH_LIST:
    case TLFS_INPUT_RESERVED:
    case TLFS_INPUT_SIMPLE_REPS:
    case TLFS_INPUT_ZERO_REPS:
    case TLFS_INPUT_START_INDEX:
    case TLFS_INPUT_RESUME:
    case TLFS_INPUT_VARIABLE_HEADER:
    case TLFS_INPUT_ALIGNMENT:
    case TLFS_INPUT_PAGE_SPAN:
    case TLFS_INPUT_GPA_RANGE:
        setup.privileges = TLFS_HV_ACCESS_HYPERCALL;
        setup.hypercalls |= TLFS_CALL_FLUSH;
        break;
    case TLFS_IPI_REMOTE:
        setup.vps = 2;
        __attribute__((fallthrough));
    case TLFS_IPI_SELF:
        setup.privileges = TLFS_HV_ACCESS_HYPERCALL | TLFS_ACCESS_CLOCK;
        setup.hypercalls = TLFS_CALL_CLUSTER_IPI;
        setup.lapic = true;
        break;
    case TLFS_IPI_VECTOR:
    case TLFS_IPI_RESERVED:
        setup.privileges = TLFS_HV_ACCESS_HYPERCALL;
        setup.hypercalls = TLFS_CALL_CLUSTER_IPI;
        setup.lapic = true;
        break;
    case TLFS_IPI_EX_SPARSE:
    case TLFS_IPI_EX_ALL:
        setup.vps = 2;
        setup.privileges = TLFS_HV_ACCESS_HYPERCALL | TLFS_ACCESS_CLOCK;
        setup.hypercalls = TLFS_CALL_CLUSTER_IPI | TLFS_CALL_EX_MASKS;
        setup.lapic = true;
        break;
    case TLFS_IPI_EX_FORMAT:
        setup.privileges = TLFS_HV_ACCESS_HYPERCALL;
        setup.hypercalls = TLFS_CALL_CLUSTER_IPI | TLFS_CALL_EX_MASKS;
        setup.lapic = true;
        break;
    case TLFS_POST_MESSAGE:
        setup.privileges = TLFS_HV_ACCESS_HYPERCALL;
        setup.call_privileges = TLFS_ACCESS_POST_MESSAGES;
        break;
    case TLFS_SIGNAL_EVENT:
        setup.privileges = TLFS_HV_ACCESS_HYPERCALL;
        setup.call_privileges = TLFS_ACCESS_SIGNAL_EVENTS;
        break;
    case TLFS_CRASH_PARAMETERS:
    case TLFS_CRASH_CONTROL:
    case TLFS_CRASH_NOTIFY:
        setup.features = TLFS_FEATURE_CRASH_MSRS;
        break;
    case TLFS_CLOCK_PROGRESS:
    case TLFS_CLOCK_READ_ONLY:
        setup.privileges = TLFS_ACCESS_CLOCK;
        break;
    case TLFS_SINT_LOCAL:
    case TLFS_SYNIC_PAGE_LOCAL:
        setup.vps = 2;
        __attribute__((fallthrough));
    case TLFS_SINT_DEFAULT:
    case TLFS_SYNIC_DEFAULT:
    case TLFS_SYNIC_VERSION:
    case TLFS_SYNIC_VERSION_READ_ONLY:
    case TLFS_SYNIC_PAGE_DEFAULT:
    case TLFS_EOM_READ:
        setup.privileges = TLFS_ACCESS_SYNIC;
        break;
    case TLFS_TIMER_DEFAULT:
    case TLFS_TIMER_AUTOENABLE:
    case TLFS_TIMER_STOP:
        setup.privileges = TLFS_ACCESS_TIMER | TLFS_ACCESS_SYNIC;
        break;
    case TLFS_TIMER_DIRECT:
        setup.features = TLFS_FEATURE_DIRECT_TIMERS;
        __attribute__((fallthrough));
    case TLFS_TIMER_ONESHOT:
    case TLFS_TIMER_PERIODIC:
    case TLFS_SINT_AUTO_EOI:
        setup.privileges = TLFS_ACCESS_TIMER | TLFS_ACCESS_SYNIC | TLFS_ACCESS_CLOCK;
        break;
    case TLFS_GUEST_IDLE:
        setup.privileges = TLFS_ACCESS_GUEST_IDLE | TLFS_ACCESS_TIMER | TLFS_ACCESS_SYNIC |
                           TLFS_ACCESS_CLOCK;
        setup.features = TLFS_FEATURE_GUEST_IDLE;
        break;
    case TLFS_TPR_ALIAS:
        setup.mode = TLFS_STATE_PROTECTED;
        __attribute__((fallthrough));
    case TLFS_EOI_WRITE_ONLY:
        setup.privileges = TLFS_ACCESS_APIC;
        break;
    case TLFS_VP_RUNTIME:
        setup.privileges = TLFS_ACCESS_VP_RUNTIME | TLFS_ACCESS_CLOCK;
        break;
    case TLFS_REFERENCE_TSC:
    case TLFS_TSC_PAGE_CONTROL:
        setup.privileges = TLFS_ACCESS_CLOCK | TLFS_ACCESS_TSC_PAGE;
        break;
    case TLFS_PROGRAM:
        TINFRA("a TLFS program has no state scenario");
    }
    if (setup.privileges & (TLFS_ACCESS_SYNIC | TLFS_ACCESS_APIC))
        setup.lapic = true;
    return tlfs_execute_state(&setup);
}
