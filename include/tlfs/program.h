/* SPDX-License-Identifier: Apache-2.0 */
#ifndef TLFS_PROGRAM_H
#define TLFS_PROGRAM_H

/*
 * Guest code for TLFS tests that program both VPs. TLFS_GUEST(id) defines the function that
 * every VP runs in 64 bit mode with interrupts disabled. It is copied into guest RAM, so it
 * must use only the inline helpers below, macros and constants. Static data, string literals
 * and calls to other functions would need relocations and do not work.
 */

#include <stddef.h>
#include "tlfs/state.h"

/* Guest physical layout after the pages shared with the state scenarios. */
enum {
    TLFS_HYPERCALL_PAGE = TLFS_STATE_SCRATCH,
    TLFS_PROGRAM_STACK1 = TLFS_HYPERCALL_PAGE + TLFS_STATE_PAGE,
    TLFS_PROGRAM_IST = TLFS_PROGRAM_STACK1 + TLFS_STATE_PAGE,
    TLFS_PROGRAM_CODE = TLFS_PROGRAM_IST + TLFS_STATE_PAGE,
    TLFS_PROGRAM_CODE_SIZE = 10 * TLFS_STATE_PAGE,
    /* One input and one output page for each VP. */
    TLFS_PROGRAM_INPUT = TLFS_PROGRAM_CODE + TLFS_PROGRAM_CODE_SIZE,
    TLFS_PROGRAM_OUTPUT = TLFS_PROGRAM_INPUT + TLFS_STATE_VPS * TLFS_STATE_PAGE,
    TLFS_PROGRAM_USER_STACK = TLFS_PROGRAM_OUTPUT + TLFS_STATE_VPS * TLFS_STATE_PAGE,
    /* Zeroed RAM for the test. */
    TLFS_PROGRAM_HEAP = TLFS_PROGRAM_USER_STACK + TLFS_STATE_PAGE,
    TLFS_PROGRAM_HEAP_PAGES = 32,
    /* Identity mapped guest physical pages without RAM. */
    TLFS_PROGRAM_NO_RAM = 0x100000,
    /* Page table backed window of 512 pages, mapped through the table at TLFS_STATE_PT. */
    TLFS_PROGRAM_WINDOW = 0x200000,
    TLFS_PROGRAM_APIC = 0xfee00000,
    /* INT with this vector leaves user mode. */
    TLFS_PROGRAM_USER_EXIT = 0x21,
};
#define PAGE(index) ((uint64_t)TLFS_PROGRAM_HEAP + (uint64_t)(index) * TLFS_STATE_PAGE)
#define NO_RAM(index) ((uint64_t)TLFS_PROGRAM_NO_RAM + (uint64_t)(index) * TLFS_STATE_PAGE)
#define WINDOW(index) ((uint64_t)TLFS_PROGRAM_WINDOW + (uint64_t)(index) * TLFS_STATE_PAGE)
#define INPUT(vp) ((uint64_t)TLFS_PROGRAM_INPUT + (uint64_t)(vp) * TLFS_STATE_PAGE)
#define OUTPUT(vp) ((uint64_t)TLFS_PROGRAM_OUTPUT + (uint64_t)(vp) * TLFS_STATE_PAGE)

enum tlfs_status {
    TLFS_COMPLETE = 1, TLFS_CHECK_FAILED, TLFS_FEATURE_MISSING, TLFS_FEATURE_PRESENT,
    TLFS_NOT_RECOMMENDED, TLFS_UNEXPECTED_FAULT, TLFS_FAULT_MISSING, TLFS_WRONG_FAULT,
    TLFS_PEER_TIMEOUT, TLFS_WAIT_TIMEOUT, TLFS_NOT_IMPLEMENTED, TLFS_UNSUPPORTED,
};
enum tlfs_relation { TLFS_EQ, TLFS_NE, TLFS_LT, TLFS_LE, TLFS_GT, TLFS_GE };
/* TLFS_EOI_ASSIST follows the EOI assist protocol of the VP assist page in shared[ASSIST_PAGE]. */
enum tlfs_eoi { TLFS_EOI_APIC, TLFS_EOI_MSR, TLFS_EOI_NONE, TLFS_EOI_ASSIST };
/*
 * Provider services for host_call(). The first two act on the SINT in SHARED[SHARED_HOST] of
 * the calling VP. The last one counts the events received over TLFS_CONNECTION_EVENT.
 * SHARED[SHARED_HOST_RESULT] receives the hypercall status or the count.
 */
enum tlfs_host_call {
    TLFS_HOST_POST_MESSAGE = 1, TLFS_HOST_SIGNAL_EVENT, TLFS_HOST_READ_EVENTS,
    /* This and all higher values go to the parent function of the test. */
    TLFS_HOST_PARENT = 0x80,
};
/* Contents of the message that TLFS_HOST_POST_MESSAGE sends. */
#define HOST_MESSAGE_TYPE 0x1234
#define HOST_MESSAGE_PORT 0x5678
#define HOST_EVENT_FLAG 70

/* Indices of struct tlfs_state_data.shared with a fixed meaning. */
enum { SHARED_HOST = 11, SHARED_HOST_RESULT, SHARED_RESETS, SHARED_ASSIST = 14 };
#define ASSIST_PAGE(vp) (SHARED_ASSIST + (vp))

#define MSR_GUEST_OS_ID UINT32_C(0x40000000)
#define MSR_HYPERCALL UINT32_C(0x40000001)
#define MSR_VP_INDEX UINT32_C(0x40000002)
#define MSR_RESET UINT32_C(0x40000003)
#define MSR_VP_RUNTIME UINT32_C(0x40000010)
#define MSR_CLOCK UINT32_C(0x40000020)
#define MSR_TSC_PAGE UINT32_C(0x40000021)
#define MSR_TSC_FREQUENCY UINT32_C(0x40000022)
#define MSR_APIC_FREQUENCY UINT32_C(0x40000023)
#define MSR_NPIEP UINT32_C(0x40000040)
#define MSR_EOI UINT32_C(0x40000070)
#define MSR_ICR UINT32_C(0x40000071)
#define MSR_TPR UINT32_C(0x40000072)
#define MSR_ASSIST UINT32_C(0x40000073)
#define MSR_SCONTROL UINT32_C(0x40000080)
#define MSR_SVERSION UINT32_C(0x40000081)
#define MSR_SIEFP UINT32_C(0x40000082)
#define MSR_SIMP UINT32_C(0x40000083)
#define MSR_EOM UINT32_C(0x40000084)
#define MSR_SINT(index) (UINT32_C(0x40000090) + (index))
#define MSR_TIMER_CONFIG(index) (UINT32_C(0x400000b0) + 2 * (index))
#define MSR_TIMER_COUNT(index) (UINT32_C(0x400000b1) + 2 * (index))
#define MSR_GUEST_IDLE UINT32_C(0x400000f0)
#define MSR_CRASH(index) (UINT32_C(0x40000100) + (index))
#define MSR_CRASH_CTL UINT32_C(0x40000105)
#define MSR_REENLIGHTENMENT UINT32_C(0x40000106)
#define MSR_TSC_EMULATION UINT32_C(0x40000107)
#define MSR_TSC_EMULATION_STATUS UINT32_C(0x40000108)
#define MSR_UNHALTED_CONFIG UINT32_C(0x40000114)
#define MSR_UNHALTED_COUNT UINT32_C(0x40000115)
#define MSR_PAT UINT32_C(0x277)
#define MSR_EFER UINT32_C(0xc0000080)
#define MSR_STAR UINT32_C(0xc0000081)
#define MSR_LSTAR UINT32_C(0xc0000082)
#define MSR_SFMASK UINT32_C(0xc0000084)
#define MSR_KERNEL_GS UINT32_C(0xc0000102)

#define ENABLE UINT64_C(1)
#define SINT_MASKED (UINT64_C(1) << 16)
#define SINT_AUTO_EOI (UINT64_C(1) << 17)
#define SINT_POLLING (UINT64_C(1) << 18)
#define TIMER_PERIODIC UINT64_C(2)
#define TIMER_LAZY UINT64_C(4)
#define TIMER_AUTO UINT64_C(8)
#define TIMER_VECTOR(vector) ((uint64_t)(vector) << 4)
#define TIMER_DIRECT (UINT64_C(1) << 12)
#define TIMER_SINT(sint) ((uint64_t)(sint) << 16)
/* 100 ns units of the reference counter. */
#define MS UINT64_C(10000)
#define TIMER_MESSAGE UINT32_C(0x80000010)
/*
 * Section 11.10 prints the payload size as the last byte of the first quadword. Hyper-V places
 * it at offset 4, followed by the message flags. Drivers for Hyper-V guests depend on that.
 */
#define MESSAGE_SIZE(slot) (load32((slot) + 4) & 0xff)
#define MESSAGE_PENDING(slot) (load32((slot) + 4) >> 8 & 1)

#define CALL_SWITCH_SPACE UINT64_C(0x0001)
#define CALL_FLUSH_SPACE UINT64_C(0x0002)
#define CALL_FLUSH_LIST UINT64_C(0x0003)
#define CALL_SPIN_WAIT UINT64_C(0x0008)
#define CALL_IPI UINT64_C(0x000b)
#define CALL_FLUSH_SPACE_EX UINT64_C(0x0013)
#define CALL_FLUSH_LIST_EX UINT64_C(0x0014)
#define CALL_IPI_EX UINT64_C(0x0015)
#define CALL_GET_REGISTERS UINT64_C(0x0050)
#define CALL_SET_REGISTERS UINT64_C(0x0051)
#define CALL_POST_MESSAGE UINT64_C(0x005c)
#define CALL_SIGNAL_EVENT UINT64_C(0x005d)
#define CALL_START_VP UINT64_C(0x0099)
#define CALL_VP_INDEX_FROM_APIC UINT64_C(0x009a)
#define CALL_FAST (UINT64_C(1) << 16)
#define CALL_VARIABLE(size) ((uint64_t)(size) << 17)
#define CALL_REPS(count) ((uint64_t)(count) << 32)
#define CALL_START(index) ((uint64_t)(index) << 48)
#define STATUS(result) ((result) & 0xffff)
#define REPS(result) ((result) >> 32 & 0xfff)
#define INVALID_CODE 2
#define INVALID_INPUT 3
#define INVALID_ALIGNMENT 4
#define INVALID_PARAMETER 5
#define ACCESS_DENIED 6
#define INVALID_PARTITION_ID 0xd
#define INVALID_VP_INDEX 0xe
#define INVALID_VP_STATE 0x15
#define INVALID_REGISTER_VALUE 0x50
#define PARTITION_SELF UINT64_MAX
#define VP_SELF UINT32_C(0xfffffffe)

#define FLUSH_ALL_PROCESSORS UINT64_C(1)
#define FLUSH_ALL_SPACES UINT64_C(2)
#define FLUSH_NON_GLOBAL UINT64_C(4)
#define SET_SPARSE UINT64_C(0)
#define SET_ALL UINT64_C(1)

#define PTE_PRESENT UINT64_C(1)
#define PTE_WRITE UINT64_C(2)
#define PTE_USER UINT64_C(4)
#define PTE_LARGE UINT64_C(0x80)
#define PTE_GLOBAL UINT64_C(0x100)
#define PTE_NX (UINT64_C(1) << 63)
#define PTE_RW (PTE_PRESENT | PTE_WRITE)

#define VECTOR_UD 6
#define VECTOR_GP 13
#define VECTOR_PF 14
#define VECTOR_MC 18

#define APIC_TPR 0x80
#define APIC_EOI 0xb0
#define APIC_SPURIOUS 0xf0
#define APIC_ISR(vector) (0x100 + 0x10 * ((vector) / 32))
#define APIC_TMR(vector) (0x180 + 0x10 * ((vector) / 32))
#define APIC_IRR(vector) (0x200 + 0x10 * ((vector) / 32))
#define APIC_ICR_LOW 0x300
#define APIC_ICR_HIGH 0x310
#define APIC_BIT(vector) (UINT32_C(1) << ((vector) % 32))

#define OS_ID UINT64_C(0x8100000000000001)
#define MARK(index) (UINT64_C(0x544c465300000000) + (index))
/* No x64 GPA space extends beyond 52 bits. */
#define GPA_LIMIT (UINT64_C(1) << 52)
#define VECTOR_A 0x60
#define VECTOR_B 0x81
#define VECTOR_C 0xa2
/* TSC cycles. The timeout is several seconds and the quiet time tens of milliseconds. */
#define TIMEOUT (UINT64_C(1) << 34)
#define QUIET (UINT64_C(1) << 26)
/* Initial value of register i in hypercall_dump(), which counts RBX, RBP, RSI, RDI, R9 to R15. */
#define DUMP_PATTERN(i) (UINT64_C(0x5a5a5a5a00000000) + (i))

#define TLFS_GUEST_CODE \
    __attribute__((target("general-regs-only"), \
                   optimize("no-jump-tables", "no-tree-switch-conversion", \
                            "no-tree-loop-distribute-patterns")))

#define TLFS_INLINE static inline TLFS_GUEST_CODE __attribute__((always_inline))

#define TLFS_DATA ((struct tlfs_state_data *)(uintptr_t)TLFS_STATE_DATA)
#define SHARED (TLFS_DATA->shared)

#define TLFS_GUEST(id) \
    extern const uint8_t __start_tlfs_##id[], __stop_tlfs_##id[]; \
    TLFS_GUEST_CODE \
    __attribute__((used, noinline, no_stack_protector, section("tlfs_" #id))) \
    static void guest_##id(struct tlfs_state *state __attribute__((unused)), \
                           uint32_t vp __attribute__((unused)))

/*
 * Defines a function that the interrupt handler of the test calls with the vector before the
 * EOI. An NMI also calls it. Place it before TLFS_GUEST() and install it with SET_HANDLER().
 */
#define TLFS_HANDLER(id) \
    TLFS_GUEST_CODE \
    __attribute__((used, noinline, no_stack_protector, section("tlfs_" #id))) \
    static void handler_##id(struct tlfs_state *state __attribute__((unused)), \
                             uint32_t vector __attribute__((unused)))
#define SET_HANDLER(id) do { \
    uint64_t handler_; \
    __asm__ ("lea %c1(%%rip), %0" : "=r"(handler_) : "i"(handler_##id)); \
    state->handler = handler_; \
} while (0)

/* Defines the host function test() that runs TLFS_GUEST(id). Settings initialize the setup. */
#define TLFS_PROGRAM_TEST(id, ...) \
    static test_result_t test(void *context) \
    { \
        (void)context; \
        struct tlfs_state_setup setup = {__VA_ARGS__}; \
        setup.program = __start_tlfs_##id; \
        setup.program_end = __stop_tlfs_##id; \
        setup.program_entry = (const uint8_t *)guest_##id; \
        setup.file = __FILE__; \
        return tlfs_run_program(setup); \
    }

TLFS_INLINE void exit_guest(struct tlfs_state *state, uint32_t status)
{
    state->status = status;
    __asm__ volatile ("1: outb %%al, %0; hlt; jmp 1b" :: "i"(TLFS_EXIT_PORT) : "memory");
    __builtin_unreachable();
}

TLFS_INLINE void check_value(struct tlfs_state *state, uint32_t line, uint64_t actual,
                             uint32_t relation, uint64_t expected)
{
    int pass = relation == TLFS_EQ ? actual == expected : relation == TLFS_NE ? actual != expected :
               relation == TLFS_LT ? actual < expected : relation == TLFS_LE ? actual <= expected :
               relation == TLFS_GT ? actual > expected : actual >= expected;
    if (pass)
        return;
    state->line = line;
    state->actual = actual;
    state->expected = expected;
    state->relation = relation;
    exit_guest(state, TLFS_CHECK_FAILED);
}
#define CHECK_EQ(got, want) check_value(state, __LINE__, (uint64_t)(got), TLFS_EQ, (uint64_t)(want))
#define CHECK_NE(got, want) check_value(state, __LINE__, (uint64_t)(got), TLFS_NE, (uint64_t)(want))
#define CHECK_LT(got, want) check_value(state, __LINE__, (uint64_t)(got), TLFS_LT, (uint64_t)(want))
#define CHECK_LE(got, want) check_value(state, __LINE__, (uint64_t)(got), TLFS_LE, (uint64_t)(want))
#define CHECK_GT(got, want) check_value(state, __LINE__, (uint64_t)(got), TLFS_GT, (uint64_t)(want))
#define CHECK_GE(got, want) check_value(state, __LINE__, (uint64_t)(got), TLFS_GE, (uint64_t)(want))

TLFS_INLINE void check_fault(struct tlfs_state *state, uint32_t line, uint32_t fault,
                             uint32_t expected)
{
    if (fault == expected)
        return;
    state->line = line;
    state->actual = fault;
    state->expected = expected;
    exit_guest(state, fault ? TLFS_WRONG_FAULT : TLFS_FAULT_MISSING);
}
/* The access must raise the given exception. */
#define CHECK_FAULT(access, vector) check_fault(state, __LINE__, (access), (vector))
#define CHECK_GP(access) CHECK_FAULT(access, VECTOR_GP)

/* Skips the test when the hypervisor does not know the hypercall. */
#define NEED_CALL(result) do { \
    if (STATUS(result) == INVALID_CODE) { \
        state->line = __LINE__; \
        exit_guest(state, TLFS_NOT_IMPLEMENTED); \
    } \
} while (0)
/* Skips the test. The reason is stated at that line. */
#define UNSUPPORTED() do { \
    state->line = __LINE__; \
    exit_guest(state, TLFS_UNSUPPORTED); \
} while (0)

TLFS_INLINE uint64_t rdtsc(void)
{
    uint32_t lo, hi;
    __asm__ volatile ("lfence; rdtsc" : "=a"(lo), "=d"(hi) :: "memory");
    return (uint64_t)hi << 32 | lo;
}

TLFS_INLINE void pause_cpu(void)
{
    __asm__ volatile ("pause" ::: "memory");
}

TLFS_INLINE void delay(uint64_t cycles)
{
    for (uint64_t start = rdtsc(); rdtsc() - start < cycles;)
        pause_cpu();
}

#define WAIT_STATUS(condition, limit) do { \
    for (uint64_t start_ = rdtsc(); !(condition);) { \
        if (rdtsc() - start_ > TIMEOUT) { \
            state->line = __LINE__; \
            exit_guest(state, (limit)); \
        } \
        pause_cpu(); \
    } \
} while (0)
/* The condition must become true within the timeout. */
#define WAIT(condition) WAIT_STATUS(condition, TLFS_WAIT_TIMEOUT)
/* Waits until the other VP reaches the same number of SYNC() calls. */
#define SYNC() do { \
    ++state->arrived; \
    WAIT_STATUS(TLFS_DATA->vp[!vp].arrived >= state->arrived, TLFS_PEER_TIMEOUT); \
} while (0)

TLFS_INLINE uint64_t rdmsr(uint32_t msr)
{
    uint32_t lo, hi;
    __asm__ volatile ("rdmsr" : "=a"(lo), "=d"(hi) : "c"(msr) : "memory");
    return (uint64_t)hi << 32 | lo;
}

TLFS_INLINE void wrmsr(uint32_t msr, uint64_t value)
{
    __asm__ volatile ("wrmsr" :: "c"(msr), "a"((uint32_t)value), "d"((uint32_t)(value >> 32))
                      : "memory");
}

/*
 * The try helpers return the vector of the exception raised by the access, or zero. The
 * exception handler continues at state->resume.
 */
#define TRY(instruction, ...) \
    __asm__ volatile ("lea 1f(%%rip), %%r11\n\t" \
                      "mov %%r11, %%gs:%c[resume]\n\t" \
                      instruction "\n" \
                      "1: movq $0, %%gs:%c[resume]" \
                      __VA_ARGS__)
#define TRY_INPUT [resume] "i"(offsetof(struct tlfs_state, resume))

TLFS_INLINE uint32_t try_rdmsr(struct tlfs_state *state, uint32_t msr, uint64_t *value)
{
    uint32_t lo = 0, hi = 0;
    state->fault = 0;
    TRY("rdmsr", : "+a"(lo), "+d"(hi) : "c"(msr), TRY_INPUT : "r11", "memory", "cc");
    *value = (uint64_t)hi << 32 | lo;
    return state->fault;
}

TLFS_INLINE uint32_t try_wrmsr(struct tlfs_state *state, uint32_t msr, uint64_t value)
{
    state->fault = 0;
    TRY("wrmsr", :: "c"(msr), "a"((uint32_t)value), "d"((uint32_t)(value >> 32)), TRY_INPUT
        : "r11", "memory", "cc");
    return state->fault;
}

TLFS_INLINE uint32_t try_load(struct tlfs_state *state, uint64_t address, uint64_t *value)
{
    uint64_t result = 0;
    state->fault = 0;
    TRY("mov (%[address]), %[result]", : [result] "+r"(result) : [address] "r"(address), TRY_INPUT
        : "r11", "memory", "cc");
    *value = result;
    return state->fault;
}

TLFS_INLINE uint32_t try_store(struct tlfs_state *state, uint64_t address, uint64_t value)
{
    state->fault = 0;
    TRY("mov %[value], (%[address])", :: [value] "r"(value), [address] "r"(address), TRY_INPUT
        : "r11", "memory", "cc");
    return state->fault;
}

/* Calls code at the address, which must return with RET. */
TLFS_INLINE uint32_t try_call(struct tlfs_state *state, uint64_t address)
{
    state->fault = 0;
    __asm__ volatile ("lea -128(%%rsp), %%rsp\n\t"
                      "push %%rbp\n\t"
                      "mov %%rsp, %%rbp\n\t"
                      "lea 1f(%%rip), %%r11\n\t"
                      "mov %%r11, %%gs:%c[resume]\n\t"
                      "call *%[address]\n"
                      "1: movq $0, %%gs:%c[resume]\n\t"
                      "mov %%rbp, %%rsp\n\t"
                      "pop %%rbp\n\t"
                      "lea 128(%%rsp), %%rsp"
                      :: [address] "a"(address), TRY_INPUT
                      : "rcx", "rdx", "r8", "r9", "r10", "r11", "memory", "cc");
    return state->fault;
}

TLFS_INLINE uint64_t load(uint64_t address)
{
    return *(volatile uint64_t *)(uintptr_t)address;
}

TLFS_INLINE void store(uint64_t address, uint64_t value)
{
    *(volatile uint64_t *)(uintptr_t)address = value;
}

TLFS_INLINE uint32_t load32(uint64_t address)
{
    return *(volatile uint32_t *)(uintptr_t)address;
}

TLFS_INLINE void store32(uint64_t address, uint32_t value)
{
    *(volatile uint32_t *)(uintptr_t)address = value;
}

TLFS_INLINE void store8(uint64_t address, uint8_t value)
{
    *(volatile uint8_t *)(uintptr_t)address = value;
}

TLFS_INLINE void fill_page(uint64_t address, uint64_t value)
{
    for (unsigned i = 0; i < TLFS_STATE_PAGE; i += 8)
        store(address + i, value + i);
}

#define CHECK_PAGE(address, value) do { \
    for (unsigned offset_ = 0; offset_ < TLFS_STATE_PAGE; offset_ += 8) \
        CHECK_EQ(load((address) + offset_), (value) + offset_); \
} while (0)

TLFS_INLINE void cpuid(uint32_t leaf, uint32_t regs[4])
{
    __asm__ volatile ("cpuid" : "=a"(regs[0]), "=b"(regs[1]), "=c"(regs[2]), "=d"(regs[3])
                      : "a"(leaf), "c"(0));
}

/* The hypervisor emulates only plain MOV forms for local APIC registers. */
TLFS_INLINE void apic_write(uint32_t reg, uint32_t value)
{
    __asm__ volatile ("movl %0, (%1)" :: "r"(value), "r"((uintptr_t)TLFS_PROGRAM_APIC + reg)
                      : "memory");
}

TLFS_INLINE uint32_t apic_read(uint32_t reg)
{
    uint32_t value;
    __asm__ volatile ("movl (%1), %0" : "=r"(value) : "r"((uintptr_t)TLFS_PROGRAM_APIC + reg)
                      : "memory");
    return value;
}

TLFS_INLINE void apic_enable(void)
{
    apic_write(APIC_SPURIOUS, 0x1ff);
}

TLFS_INLINE uint32_t apic_pending(uint32_t vector)
{
    return !!(apic_read(APIC_IRR(vector)) & APIC_BIT(vector));
}

TLFS_INLINE uint32_t apic_in_service(uint32_t vector)
{
    return !!(apic_read(APIC_ISR(vector)) & APIC_BIT(vector));
}

/* Interrupt handlers use their own stack and leave the red zone alone. */
TLFS_INLINE void irq_on(void)
{
    __asm__ volatile ("sti; nop" ::: "memory");
}

TLFS_INLINE void irq_off(void)
{
    __asm__ volatile ("cli" ::: "memory");
}

/* Sleeps until an interrupt arrives. An interrupt that is already pending ends the sleep. */
TLFS_INLINE void halt(void)
{
    __asm__ volatile ("sti; hlt; cli" ::: "memory");
}

/* The VP must take exactly count interrupts since the start of the test. */
#define EXPECT_INTERRUPTS(count) do { \
    irq_on(); \
    WAIT(state->interrupts >= (count)); \
    irq_off(); \
    CHECK_EQ(state->interrupts, (count)); \
} while (0)
/* No further interrupt may arrive for a while with interrupts enabled. */
#define EXPECT_QUIET() do { \
    uint32_t before_ = state->interrupts; \
    irq_on(); \
    delay(QUIET); \
    irq_off(); \
    CHECK_EQ(state->interrupts, before_); \
} while (0)

/* Port accesses of 1, 2 or 4 bytes. Reads replace only that part of value. */
TLFS_INLINE void port_out(unsigned size, uint16_t port, uint32_t value)
{
    if (size == 1)
        __asm__ volatile ("outb %b0, %1" :: "a"(value), "d"(port) : "memory");
    else if (size == 2)
        __asm__ volatile ("outw %w0, %1" :: "a"(value), "d"(port) : "memory");
    else
        __asm__ volatile ("outl %0, %1" :: "a"(value), "d"(port) : "memory");
}

TLFS_INLINE uint32_t port_in(unsigned size, uint16_t port, uint32_t value)
{
    if (size == 1)
        __asm__ volatile ("inb %1, %b0" : "+a"(value) : "d"(port) : "memory");
    else if (size == 2)
        __asm__ volatile ("inw %1, %w0" : "+a"(value) : "d"(port) : "memory");
    else
        __asm__ volatile ("inl %1, %0" : "+a"(value) : "d"(port) : "memory");
    return value;
}

TLFS_INLINE void host_call(uint8_t service)
{
    __asm__ volatile ("outb %0, %1" :: "a"(service), "i"(TLFS_STATE_HOST_PORT) : "memory");
}

TLFS_INLINE uint64_t hypercall_at(uint64_t page, uint64_t control, uint64_t input, uint64_t output)
{
    register uint64_t r8 __asm__("r8") = output;
    uint64_t result;
    /* The call pushes below RSP. Step over the red zone of the caller. */
    __asm__ volatile ("lea -128(%%rsp), %%rsp\n\t"
                      "call *%[page]\n\t"
                      "lea 128(%%rsp), %%rsp"
                      : "=a"(result), "+c"(control), "+d"(input), "+r"(r8)
                      : [page] "r"(page)
                      : "r9", "r10", "r11", "memory", "cc");
    return result;
}

TLFS_INLINE uint64_t hypercall(uint64_t control, uint64_t input, uint64_t output)
{
    return hypercall_at(TLFS_HYPERCALL_PAGE, control, input, output);
}

/*
 * Gives the other general purpose registers known values and saves all of them to
 * state->dump afterwards. Entry 0 is RCX, entries 1 to 11 follow DUMP_PATTERN(), entry 12 is
 * RDX and entry 13 is R8.
 */
TLFS_INLINE uint64_t hypercall_dump(uint64_t control, uint64_t input, uint64_t output)
{
    register uint64_t r8 __asm__("r8") = output;
    uint64_t result;
    __asm__ volatile ("lea -128(%%rsp), %%rsp\n\t"
                      "push %%rbx\n\t"
                      "push %%rbp\n\t"
                      "push %%r12\n\t"
                      "push %%r13\n\t"
                      "push %%r14\n\t"
                      "push %%r15\n\t"
                      "mov %[base], %%r11\n\t"
                      "lea 1(%%r11), %%rbx\n\t"
                      "lea 2(%%r11), %%rbp\n\t"
                      "lea 3(%%r11), %%rsi\n\t"
                      "lea 4(%%r11), %%rdi\n\t"
                      "lea 5(%%r11), %%r9\n\t"
                      "lea 6(%%r11), %%r10\n\t"
                      "lea 8(%%r11), %%r12\n\t"
                      "lea 9(%%r11), %%r13\n\t"
                      "lea 10(%%r11), %%r14\n\t"
                      "lea 11(%%r11), %%r15\n\t"
                      "lea 7(%%r11), %%r11\n\t"
                      "mov %[page], %%eax\n\t"
                      "call *%%rax\n\t"
                      "mov %%rcx, %%gs:%c[dump]\n\t"
                      "mov %%rbx, %%gs:%c[dump] + 8\n\t"
                      "mov %%rbp, %%gs:%c[dump] + 16\n\t"
                      "mov %%rsi, %%gs:%c[dump] + 24\n\t"
                      "mov %%rdi, %%gs:%c[dump] + 32\n\t"
                      "mov %%r9, %%gs:%c[dump] + 40\n\t"
                      "mov %%r10, %%gs:%c[dump] + 48\n\t"
                      "mov %%r11, %%gs:%c[dump] + 56\n\t"
                      "mov %%r12, %%gs:%c[dump] + 64\n\t"
                      "mov %%r13, %%gs:%c[dump] + 72\n\t"
                      "mov %%r14, %%gs:%c[dump] + 80\n\t"
                      "mov %%r15, %%gs:%c[dump] + 88\n\t"
                      "mov %%rdx, %%gs:%c[dump] + 96\n\t"
                      "mov %%r8, %%gs:%c[dump] + 104\n\t"
                      "pop %%r15\n\t"
                      "pop %%r14\n\t"
                      "pop %%r13\n\t"
                      "pop %%r12\n\t"
                      "pop %%rbp\n\t"
                      "pop %%rbx\n\t"
                      "lea 128(%%rsp), %%rsp"
                      : "=a"(result), "+c"(control), "+d"(input), "+r"(r8)
                      : [page] "i"(TLFS_HYPERCALL_PAGE), [base] "i"(DUMP_PATTERN(0)),
                        [dump] "i"(offsetof(struct tlfs_state, dump))
                      : "rsi", "rdi", "r9", "r10", "r11", "memory", "cc");
    return result;
}

#define CHECK_PRESERVED() do { \
    for (unsigned i_ = 1; i_ < 12; ++i_) \
        CHECK_EQ(state->dump[i_], DUMP_PATTERN(i_)); \
} while (0)

/*
 * Passes the 14 quadwords of block in RDX, R8 and XMM0 to XMM5 and writes the registers back
 * after the hypercall. Returns the exception vector in *fault.
 */
TLFS_INLINE uint64_t hypercall_xmm(struct tlfs_state *state, uint64_t control,
                                   volatile uint64_t *block, uint32_t *fault)
{
    register uint64_t r8 __asm__("r8") = block[1];
    uint64_t rdx = block[0], result = UINT64_MAX;
    state->fault = 0;
    __asm__ volatile ("lea -128(%%rsp), %%rsp\n\t"
                      "movdqu 16(%[block]), %%xmm0\n\t"
                      "movdqu 32(%[block]), %%xmm1\n\t"
                      "movdqu 48(%[block]), %%xmm2\n\t"
                      "movdqu 64(%[block]), %%xmm3\n\t"
                      "movdqu 80(%[block]), %%xmm4\n\t"
                      "movdqu 96(%[block]), %%xmm5\n\t"
                      "push %%rbp\n\t"
                      "mov %%rsp, %%rbp\n\t"
                      "lea 1f(%%rip), %%r11\n\t"
                      "mov %%r11, %%gs:%c[resume]\n\t"
                      "mov %[page], %%r11d\n\t"
                      "call *%%r11\n"
                      "1: movq $0, %%gs:%c[resume]\n\t"
                      "mov %%rbp, %%rsp\n\t"
                      "pop %%rbp\n\t"
                      "movdqu %%xmm0, 16(%[block])\n\t"
                      "movdqu %%xmm1, 32(%[block])\n\t"
                      "movdqu %%xmm2, 48(%[block])\n\t"
                      "movdqu %%xmm3, 64(%[block])\n\t"
                      "movdqu %%xmm4, 80(%[block])\n\t"
                      "movdqu %%xmm5, 96(%[block])\n\t"
                      "lea 128(%%rsp), %%rsp"
                      : "+a"(result), "+c"(control), "+d"(rdx), "+r"(r8)
                      : [block] "b"(block), [page] "i"(TLFS_HYPERCALL_PAGE), TRY_INPUT
                      : "r9", "r10", "r11", "memory", "cc");
    block[0] = rdx;
    block[1] = r8;
    *fault = state->fault;
    return result;
}

/* Indices of state->regs32. */
enum { REG32_EAX, REG32_EBX, REG32_ECX, REG32_EDX, REG32_ESI, REG32_EDI, REG32_EBP };

/*
 * Calls the code at address from 32 bit code with state->regs32 and saves the registers there.
 * EBP holds the address of the state. The caller runs in compatibility mode, or in protected
 * mode without paging when unpaged is set.
 */
TLFS_INLINE void call32(struct tlfs_state *state, uint64_t address, uint32_t unpaged)
{
    struct tlfs_state *current = state;
    state->page32 = (uint32_t)address;
    __asm__ volatile (
        "lea -128(%%rsp), %%rsp\n\t"
        "push %%rbx\n\t"
        "push %%rbp\n\t"
        "mov %%rsp, %%gs:%c[rsp]\n\t"
        "mov %[state], %%rbp\n\t"
        "lea 9f(%%rip), %%rax\n\t"
        "mov %%eax, %c[far](%%rbp)\n\t"
        "movl $0x08, %c[far] + 4(%%rbp)\n\t"
        "pushq $0x20\n\t"
        "lea 1f(%%rip), %%rax\n\t"
        "push %%rax\n\t"
        "lretq\n"
        ".code32\n"
        "1:\n\t"
        "test %%edi, %%edi\n\t"
        "jz 2f\n\t"
        "mov %%cr0, %%eax\n\t"
        "btr $31, %%eax\n\t"
        "mov %%eax, %%cr0\n\t"
        "jmp 2f\n"
        "2:\n\t"
        "push %%edi\n\t"
        "push %%ebp\n\t"
        "mov %c[regs] + 4(%%ebp), %%ebx\n\t"
        "mov %c[regs] + 8(%%ebp), %%ecx\n\t"
        "mov %c[regs] + 12(%%ebp), %%edx\n\t"
        "mov %c[regs] + 16(%%ebp), %%esi\n\t"
        "mov %c[regs] + 20(%%ebp), %%edi\n\t"
        "mov %c[regs](%%ebp), %%eax\n\t"
        "call *%c[page](%%ebp)\n\t"
        "xchg %%ebp, (%%esp)\n\t"
        "mov %%eax, %c[regs](%%ebp)\n\t"
        "mov %%ebx, %c[regs] + 4(%%ebp)\n\t"
        "mov %%ecx, %c[regs] + 8(%%ebp)\n\t"
        "mov %%edx, %c[regs] + 12(%%ebp)\n\t"
        "mov %%esi, %c[regs] + 16(%%ebp)\n\t"
        "mov %%edi, %c[regs] + 20(%%ebp)\n\t"
        "pop %%eax\n\t"
        "mov %%eax, %c[regs] + 24(%%ebp)\n\t"
        "pop %%edi\n\t"
        "test %%edi, %%edi\n\t"
        "jz 3f\n\t"
        "mov %%cr0, %%eax\n\t"
        "bts $31, %%eax\n\t"
        "mov %%eax, %%cr0\n\t"
        "jmp 3f\n"
        "3: ljmp *%c[far](%%ebp)\n"
        ".code64\n"
        "9:\n\t"
        "mov %%gs:%c[rsp], %%rsp\n\t"
        "pop %%rbp\n\t"
        "pop %%rbx\n\t"
        "lea 128(%%rsp), %%rsp"
        : "+D"(unpaged), [state] "+S"(current)
        : [rsp] "i"(offsetof(struct tlfs_state, user_rsp)),
          [far] "i"(offsetof(struct tlfs_state, far32)),
          [regs] "i"(offsetof(struct tlfs_state, regs32)),
          [page] "i"(offsetof(struct tlfs_state, page32))
        : "rax", "rcx", "rdx", "r8", "r9", "r10", "r11", "r12", "r13", "r14", "r15", "memory",
          "cc");
}

TLFS_INLINE void hypercall32(struct tlfs_state *state, uint32_t unpaged)
{
    call32(state, TLFS_HYPERCALL_PAGE, unpaged);
}

/*
 * Runs the steps of state->paging32 in 32 bit mode with the given CR3 and CR4. The tables must
 * map the first 2 MiB one to one. Write protection for the supervisor is off meanwhile.
 */
TLFS_INLINE void paging32(struct tlfs_state *state)
{
    struct tlfs_state *current = state;
    state->page32 = TLFS_HYPERCALL_PAGE;
#define PAGING32(name) offsetof(struct tlfs_state, paging32.name)
    __asm__ volatile (
        "lea -128(%%rsp), %%rsp\n\t"
        "push %%rbx\n\t"
        "push %%rbp\n\t"
        "mov %%rsp, %%gs:%c[rsp]\n\t"
        "mov %[state], %%rbp\n\t"
        "lea 9f(%%rip), %%rax\n\t"
        "mov %%eax, %c[far](%%rbp)\n\t"
        "movl $0x08, %c[far] + 4(%%rbp)\n\t"
        "pushq $0x20\n\t"
        "lea 1f(%%rip), %%rax\n\t"
        "push %%rax\n\t"
        "lretq\n"
        ".code32\n"
        "1:\n\t"
        "mov %%cr0, %%eax\n\t"
        "and $0x7ffeffff, %%eax\n\t"
        "mov %%eax, %%cr0\n\t"
        "jmp 2f\n"
        "2:\n\t"
        "mov $0xc0000080, %%ecx\n\t"
        "rdmsr\n\t"
        "mov %%eax, %c[efer](%%ebp)\n\t"
        "btr $8, %%eax\n\t"
        "wrmsr\n\t"
        "mov %%cr4, %%eax\n\t"
        "mov %%eax, %c[old4](%%ebp)\n\t"
        "mov %%cr3, %%eax\n\t"
        "mov %%eax, %c[old3](%%ebp)\n\t"
        "mov %c[cr4](%%ebp), %%eax\n\t"
        "mov %%eax, %%cr4\n\t"
        "mov %c[cr3](%%ebp), %%eax\n\t"
        "mov %%eax, %%cr3\n\t"
        "mov %%cr0, %%eax\n\t"
        "bts $31, %%eax\n\t"
        "mov %%eax, %%cr0\n\t"
        "jmp 3f\n"
        "3:\n\t"
        "mov %c[address](%%ebp), %%ebx\n\t"
        "mov (%%ebx), %%eax\n\t"
        "mov %%eax, %c[before](%%ebp)\n\t"
        "mov %c[entry](%%ebp), %%ecx\n\t"
        "mov %c[value](%%ebp), %%eax\n\t"
        "mov %%eax, (%%ecx)\n\t"
        "mov %c[toggle](%%ebp), %%edx\n\t"
        "test %%edx, %%edx\n\t"
        "jz 4f\n\t"
        "mov %%cr4, %%eax\n\t"
        "xor %%edx, %%eax\n\t"
        "mov %%eax, %%cr4\n\t"
        "jmp 5f\n"
        "4:\n\t"
        "push %%ebp\n\t"
        "mov %c[regs] + 4(%%ebp), %%ebx\n\t"
        "mov %c[regs] + 8(%%ebp), %%ecx\n\t"
        "mov %c[regs] + 12(%%ebp), %%edx\n\t"
        "mov %c[regs] + 16(%%ebp), %%esi\n\t"
        "mov %c[regs] + 20(%%ebp), %%edi\n\t"
        "mov %c[regs](%%ebp), %%eax\n\t"
        "call *%c[page](%%ebp)\n\t"
        "pop %%ebp\n\t"
        "mov %%eax, %c[regs](%%ebp)\n\t"
        "mov %%edx, %c[regs] + 12(%%ebp)\n"
        "5:\n\t"
        "mov %c[address](%%ebp), %%ebx\n\t"
        "mov (%%ebx), %%eax\n\t"
        "mov %%eax, %c[after](%%ebp)\n\t"
        "mov %%cr0, %%eax\n\t"
        "btr $31, %%eax\n\t"
        "mov %%eax, %%cr0\n\t"
        "jmp 6f\n"
        "6:\n\t"
        "mov %c[old3](%%ebp), %%eax\n\t"
        "mov %%eax, %%cr3\n\t"
        "mov %c[old4](%%ebp), %%eax\n\t"
        "mov %%eax, %%cr4\n\t"
        "mov $0xc0000080, %%ecx\n\t"
        "rdmsr\n\t"
        "mov %c[efer](%%ebp), %%eax\n\t"
        "wrmsr\n\t"
        "mov %%cr0, %%eax\n\t"
        "or $0x80010000, %%eax\n\t"
        "mov %%eax, %%cr0\n\t"
        "jmp 7f\n"
        "7: ljmp *%c[far](%%ebp)\n"
        ".code64\n"
        "9:\n\t"
        "mov %%gs:%c[rsp], %%rsp\n\t"
        "pop %%rbp\n\t"
        "pop %%rbx\n\t"
        "lea 128(%%rsp), %%rsp"
        : [state] "+S"(current)
        : [rsp] "i"(offsetof(struct tlfs_state, user_rsp)),
          [far] "i"(offsetof(struct tlfs_state, far32)),
          [regs] "i"(offsetof(struct tlfs_state, regs32)),
          [page] "i"(offsetof(struct tlfs_state, page32)), [cr3] "i"(PAGING32(cr3)),
          [cr4] "i"(PAGING32(cr4)), [address] "i"(PAGING32(address)),
          [entry] "i"(PAGING32(entry)), [value] "i"(PAGING32(value)),
          [toggle] "i"(PAGING32(toggle)), [before] "i"(PAGING32(before)),
          [after] "i"(PAGING32(after)), [old3] "i"(PAGING32(saved_cr3)),
          [old4] "i"(PAGING32(saved_cr4)), [efer] "i"(PAGING32(saved_efer))
        : "rax", "rcx", "rdx", "rdi", "r8", "r9", "r10", "r11", "r12", "r13", "r14", "r15",
          "memory", "cc");
#undef PAGING32
}

/*
 * Runs the instruction in user mode with the given RFLAGS and returns the exception vector, or
 * zero. The operand is in RAX. The test needs .user = true.
 */
#define TRY_USER_FLAGS(state, flags, instruction, operand) __extension__ ({ \
    uint64_t rax_ = (operand); \
    (state)->fault = 0; \
    __asm__ volatile ("lea -128(%%rsp), %%rsp\n\t" \
                      "push %%rbx\n\t" \
                      "push %%rbp\n\t" \
                      "mov %%rsp, %%gs:%c[rsp]\n\t" \
                      "lea 9f(%%rip), %%rcx\n\t" \
                      "mov %%rcx, %%gs:%c[rip]\n\t" \
                      "lea 2f(%%rip), %%rcx\n\t" \
                      "mov %%rcx, %%gs:%c[resume]\n\t" \
                      "pushq $0x33\n\t" \
                      "pushq %[stack]\n\t" \
                      "pushq %[rflags]\n\t" \
                      "pushq $0x2b\n\t" \
                      "lea 1f(%%rip), %%rcx\n\t" \
                      "push %%rcx\n\t" \
                      "iretq\n" \
                      "1:\n\t" \
                      instruction "\n" \
                      "2: int %[leave]\n" \
                      "9: movq $0, %%gs:%c[resume]\n\t" \
                      "pop %%rbp\n\t" \
                      "pop %%rbx\n\t" \
                      "lea 128(%%rsp), %%rsp" \
                      : "+a"(rax_) \
                      : [rsp] "i"(offsetof(struct tlfs_state, user_rsp)), \
                        [rip] "i"(offsetof(struct tlfs_state, user_rip)), TRY_INPUT, \
                        [rflags] "i"(flags), \
                        [stack] "i"(TLFS_PROGRAM_USER_STACK + TLFS_STATE_PAGE - 64), \
                        [leave] "i"(TLFS_PROGRAM_USER_EXIT) \
                      : "rcx", "rdx", "rsi", "rdi", "r8", "r9", "r10", "r11", "memory", "cc"); \
    (state)->fault; \
})

/* Runs the instruction in user mode with IOPL 0. */
#define TRY_USER(state, instruction, operand) TRY_USER_FLAGS(state, 2, instruction, operand)

/* Reads and writes of the MSR in user mode must raise #GP. */
#define CHECK_USER_GP(msr) do { \
    CHECK_FAULT(TRY_USER(state, "mov %%eax, %%ecx; rdmsr", (msr)), VECTOR_GP); \
    CHECK_FAULT(TRY_USER(state, "mov %%eax, %%ecx; mov $0, %%edx; wrmsr", (msr)), VECTOR_GP); \
} while (0)

#define ENABLE_HYPERCALLS() do { \
    wrmsr(MSR_GUEST_OS_ID, OS_ID); \
    wrmsr(MSR_HYPERCALL, TLFS_HYPERCALL_PAGE | ENABLE); \
    CHECK_EQ(rdmsr(MSR_HYPERCALL) & ENABLE, ENABLE); \
} while (0)

/* Paging. The window starts unmapped. */
TLFS_INLINE uint64_t read_cr3(void)
{
    uint64_t value;
    __asm__ volatile ("mov %%cr3, %0" : "=r"(value) :: "memory");
    return value;
}

TLFS_INLINE void write_cr3(uint64_t value)
{
    __asm__ volatile ("mov %0, %%cr3" :: "r"(value) : "memory");
}

TLFS_INLINE uint64_t read_cr4(void)
{
    uint64_t value;
    __asm__ volatile ("mov %%cr4, %0" : "=r"(value) :: "memory");
    return value;
}

TLFS_INLINE void write_cr4(uint64_t value)
{
    __asm__ volatile ("mov %0, %%cr4" :: "r"(value) : "memory");
}

TLFS_INLINE void invlpg(uint64_t address)
{
    __asm__ volatile ("invlpg (%0)" :: "r"(address) : "memory");
}

TLFS_INLINE uint32_t cpu_has_pcid(void)
{
    uint32_t regs[4];
    cpuid(1, regs);
    return regs[2] >> 17 & 1;
}

/* Sends a fixed interrupt through the local APIC. SHARED[8 + vp] must hold the APIC IDs. */
#define APIC_ID_REGISTER 0x20
TLFS_INLINE void share_apic_id(uint32_t vp)
{
    SHARED[8 + vp] = apic_read(APIC_ID_REGISTER) >> 24;
}

TLFS_INLINE void send_ipi(uint32_t target, uint32_t vector)
{
    apic_write(APIC_ICR_HIGH, (uint32_t)SHARED[8 + target] << 24);
    apic_write(APIC_ICR_LOW, 0x4000 | vector);
}

/* Changes a window mapping without any TLB flush. */
TLFS_INLINE void map(unsigned index, uint64_t entry)
{
    store(TLFS_STATE_PT + 8 * (uint64_t)index, entry);
}

/*
 * Builds a second address space in the heap pages first to first + 3. It shares everything
 * except the window, whose page table is page first + 3.
 */
TLFS_INLINE uint64_t build_space(unsigned first)
{
    for (unsigned i = 0; i < 512; ++i) {
        store(PAGE(first) + 8 * i, load(TLFS_STATE_BASE + 8 * i));
        store(PAGE(first + 1) + 8 * i, load(TLFS_STATE_BASE + TLFS_STATE_PAGE + 8 * i));
        store(PAGE(first + 2) + 8 * i, load(TLFS_STATE_BASE + 2 * TLFS_STATE_PAGE + 8 * i));
        store(PAGE(first + 3) + 8 * i, 0);
    }
    store(PAGE(first), PAGE(first + 1) | PTE_RW | PTE_USER);
    store(PAGE(first + 1), PAGE(first + 2) | PTE_RW | PTE_USER);
    store(PAGE(first + 2) + 8, PAGE(first + 3) | PTE_RW | PTE_USER);
    return PAGE(first);
}

/*
 * Tables for paging32() in the heap pages first to first + 2. The window at WINDOW(0) uses 4 KiB
 * pages and LARGE32 is a large page that maps the first guest RAM.
 */
#define LARGE32 0x800000
#define CR4_PSE (1U << 4)
#define CR4_PAE (1U << 5)
#define CR4_PGE (1U << 7)
TLFS_INLINE void build_paging32(struct tlfs_state *state, unsigned first, uint32_t pae)
{
    uint64_t root = PAGE(first), directory = pae ? PAGE(first + 1) : root;
    uint64_t table = PAGE(first + 2);
    for (unsigned i = 0; i < TLFS_STATE_PAGE; i += 8) {
        store(root + i, 0);
        store(directory + i, 0);
        store(table + i, 0);
    }
    if (pae) {
        store(root, directory | PTE_PRESENT);
        store(directory, PTE_LARGE | PTE_RW);
        store(directory + 8 * (WINDOW(0) >> 21), table | PTE_RW);
        store(directory + 8 * (LARGE32 >> 21), PTE_LARGE | PTE_RW);
    } else {
        for (uint32_t i = 0; i < 512; ++i)
            store32(table + 4 * i, i << 12 | PTE_RW);
        store32(directory, (uint32_t)table | PTE_RW);
        store32(directory + 4 * (LARGE32 >> 22), PTE_LARGE | PTE_RW);
    }
    state->paging32.cr3 = (uint32_t)root;
    state->paging32.cr4 = pae ? CR4_PAE : CR4_PSE;
    state->paging32.toggle = 0;
}

/* Fills the input header shared by both flush calls. */
TLFS_INLINE void flush_input(uint32_t vp, uint64_t space, uint64_t flags, uint64_t mask)
{
    store(INPUT(vp), space);
    store(INPUT(vp) + 8, flags);
    store(INPUT(vp) + 16, mask);
}

TLFS_INLINE uint64_t flush_space(uint32_t vp, uint64_t space, uint64_t flags, uint64_t mask)
{
    flush_input(vp, space, flags, mask);
    return hypercall(CALL_FLUSH_SPACE, INPUT(vp), 0);
}

/* Entry i of an address list. */
TLFS_INLINE void flush_entry(uint32_t vp, unsigned i, uint64_t entry)
{
    store(INPUT(vp) + 24 + 8 * (uint64_t)i, entry);
}

TLFS_INLINE uint64_t flush_list(uint32_t vp, uint64_t space, uint64_t flags, uint64_t mask,
                                unsigned count)
{
    flush_input(vp, space, flags, mask);
    return hypercall(CALL_FLUSH_LIST | CALL_REPS(count), INPUT(vp), 0);
}

/* Header of an Ex flush with a processor set of one bank. An address list starts at offset 40. */
TLFS_INLINE void flush_input_ex(uint32_t vp, uint64_t flags, uint64_t format, uint64_t banks,
                                uint64_t bank)
{
    store(INPUT(vp), read_cr3());
    store(INPUT(vp) + 8, flags);
    store(INPUT(vp) + 16, format);
    store(INPUT(vp) + 24, banks);
    store(INPUT(vp) + 32, bank);
}

/* Number of banks in the processor sets of this hypervisor, from its VP limit. */
TLFS_INLINE unsigned vp_banks(void)
{
    uint32_t regs[4];
    cpuid(0x40000005, regs);
    unsigned banks = (regs[0] + 63) / 64;
    return !banks ? 1 : banks > 64 ? 64 : banks;
}

/* Ex flush calls with the given number of bank masks in the variable header. */
TLFS_INLINE uint64_t flush_space_ex(uint32_t vp, unsigned banks)
{
    return hypercall(CALL_FLUSH_SPACE_EX | CALL_VARIABLE(banks), INPUT(vp), 0);
}

TLFS_INLINE uint64_t flush_list_ex(uint32_t vp, unsigned banks, unsigned count)
{
    return hypercall(CALL_FLUSH_LIST_EX | CALL_VARIABLE(banks) | CALL_REPS(count), INPUT(vp), 0);
}

/* SynIC and timers. */
TLFS_INLINE void synic_enable(uint64_t sim)
{
    apic_enable();
    wrmsr(MSR_SIMP, sim | ENABLE);
    wrmsr(MSR_SCONTROL, ENABLE);
}

#define SLOT(sim, sint) ((sim) + 256 * (uint64_t)(sint))
TLFS_INLINE uint32_t message_type(uint64_t slot)
{
    return load32(slot);
}

/* Starts a one shot timer that sends its message to a SINT and returns the deadline. */
TLFS_INLINE uint64_t timer_start(unsigned timer, unsigned sint, uint64_t ticks)
{
    uint64_t deadline = rdmsr(MSR_CLOCK) + ticks;
    wrmsr(MSR_TIMER_CONFIG(timer), 0);
    wrmsr(MSR_TIMER_COUNT(timer), deadline);
    wrmsr(MSR_TIMER_CONFIG(timer), TIMER_SINT(sint) | ENABLE);
    return deadline;
}

/* A one shot timer clears its enable bit when it expires. */
#define WAIT_EXPIRED(timer) WAIT(!(rdmsr(MSR_TIMER_CONFIG(timer)) & ENABLE))

/* Arms a one shot timer that ends HLT if the interrupt under test is lost. */
#define WATCHDOG_VECTOR 0xe1

/* Computes the reference time from the reference TSC page. Returns zero if it is invalid. */
TLFS_INLINE uint64_t reference_time(uint64_t page)
{
    for (;;) {
        uint32_t sequence = load32(page);
        if (!sequence)
            return 0;
        uint64_t scale = load(page + 8), offset = load(page + 16), tsc = rdtsc(), high;
        __asm__ ("mulq %2" : "=d"(high), "+a"(tsc) : "r"(scale) : "cc");
        if (load32(page) == sequence)
            return high + offset;
    }
}

/* Privileges for tests that receive timer messages. */
#define SYNIC_TIMERS (TLFS_ACCESS_SYNIC | TLFS_ACCESS_TIMER | TLFS_ACCESS_CLOCK)

/* Enables the SIM page at PAGE(0) and routes SINT1 to VECTOR_A. */
#define SETUP_SINT1() do { \
    synic_enable(PAGE(0)); \
    wrmsr(MSR_SINT(1), VECTOR_A); \
} while (0)

/*
 * Leaves the message of timer 0 in the slot of SINT1 and the message of timer 1 in the queue.
 * The interrupt of the first message has been taken.
 */
#define QUEUE_SECOND_MESSAGE() do { \
    timer_start(0, 1, 0); \
    WAIT(message_type(SLOT(PAGE(0), 1)) == TIMER_MESSAGE); \
    EXPECT_INTERRUPTS(1); \
    timer_start(1, 1, 0); \
    EXPECT_QUIET(); \
} while (0)
/* Timer index of the message in a slot. */
#define MESSAGE_TIMER(slot) load32((slot) + 16)
#define MESSAGE_EXPIRATION(slot) load((slot) + 24)
#define MESSAGE_DELIVERY(slot) load((slot) + 32)

/* Waits for the reference counter. */
#define WAIT_CLOCK(time) WAIT(rdmsr(MSR_CLOCK) >= (time))

/* Remaps WINDOW(0) and evaluates flush, which must succeed and make the change visible. */
#define CHECK_LOCAL_REMAP(flush) do { \
    store(PAGE(0), MARK(0)); \
    store(PAGE(1), MARK(1)); \
    map(0, PAGE(0) | PTE_RW); \
    invlpg(WINDOW(0)); \
    CHECK_EQ(load(WINDOW(0)), MARK(0)); \
    map(0, PAGE(1) | PTE_RW); \
    CHECK_EQ(STATUS(flush), 0); \
    CHECK_EQ(load(WINDOW(0)), MARK(1)); \
} while (0)

/*
 * VP1 caches the mapping of WINDOW(0). VP0 remaps it and evaluates flush. VP1, which spins
 * meanwhile, must then see the new mapping. VP0 must have enabled hypercalls.
 */
#define CHECK_REMOTE_REMAP(flush) do { \
    if (vp == 0) { \
        store(PAGE(0), MARK(0)); \
        store(PAGE(1), MARK(1)); \
        map(0, PAGE(0) | PTE_RW); \
    } \
    SYNC(); \
    if (vp == 1) { \
        invlpg(WINDOW(0)); \
        CHECK_EQ(load(WINDOW(0)), MARK(0)); \
    } \
    SYNC(); \
    if (vp == 0) { \
        map(0, PAGE(1) | PTE_RW); \
        CHECK_EQ(STATUS(flush), 0); \
    } \
    SYNC(); \
    if (vp == 1) \
        CHECK_EQ(load(WINDOW(0)), MARK(1)); \
    SYNC(); \
} while (0)

/* Sends a fixed interrupt to the calling VP through the local APIC. */
TLFS_INLINE void self_ipi(uint32_t vector)
{
    apic_write(APIC_ICR_LOW, 0x44000 | vector);
}

TLFS_INLINE uint64_t cluster_ipi(uint64_t vector, uint64_t mask)
{
    return hypercall(CALL_IPI | CALL_FAST, vector, mask);
}

/* Input of an Ex IPI with a processor set of one bank. */
TLFS_INLINE void ipi_input_ex(uint32_t vp, uint64_t vector, uint64_t format, uint64_t banks,
                              uint64_t bank)
{
    store(INPUT(vp), vector);
    store(INPUT(vp) + 8, format);
    store(INPUT(vp) + 16, banks);
    store(INPUT(vp) + 24, bank);
}

TLFS_INLINE uint64_t cluster_ipi_ex(uint32_t vp, unsigned banks)
{
    return hypercall(CALL_IPI_EX | CALL_VARIABLE(banks), INPUT(vp), 0);
}

/* VP register names. */
#define REG_CR3 UINT32_C(0x00040002)
#define REG_CS UINT32_C(0x00060001)
#define REG_SS UINT32_C(0x00060002)
#define REG_IDTR UINT32_C(0x00070000)
#define REG_GDTR UINT32_C(0x00070001)
#define REG_EFER UINT32_C(0x00080001)
#define REG_KERNEL_GS UINT32_C(0x00080002)
#define REG_STAR UINT32_C(0x00080008)
#define REG_LSTAR UINT32_C(0x00080009)
#define REG_SFMASK UINT32_C(0x0008000b)
#define REG_INVALID UINT32_C(0xffffffff)

/* Header of a call on the registers of the calling VP. The name list starts at offset 16. */
TLFS_INLINE void register_input(uint32_t vp)
{
    store(INPUT(vp), PARTITION_SELF);
    store(INPUT(vp) + 8, VP_SELF);
}

TLFS_INLINE void register_name(uint32_t vp, unsigned index, uint32_t name)
{
    store32(INPUT(vp) + 16 + 4 * (uint64_t)index, name);
}

TLFS_INLINE uint64_t get_registers(uint32_t vp, unsigned count)
{
    return hypercall(CALL_GET_REGISTERS | CALL_REPS(count), INPUT(vp), OUTPUT(vp));
}

/* Input is an all zero VTL and one APIC ID in each quadword from offset 16. */
TLFS_INLINE uint64_t vp_index_from_apic(uint32_t vp, unsigned count)
{
    store(INPUT(vp), PARTITION_SELF);
    store(INPUT(vp) + 8, 0);
    return hypercall(CALL_VP_INDEX_FROM_APIC | CALL_REPS(count), INPUT(vp), OUTPUT(vp));
}

/* Offsets in the input of HvStartVirtualProcessor. */
enum {
    START_RIP = 16, START_RSP = 24, START_RFLAGS = 32, START_CS = 40, START_DS = 56,
    START_ES = 72, START_FS = 88, START_GS = 104, START_SS = 120, START_TR = 136,
    START_LDTR = 152, START_IDTR = 168, START_GDTR = 184, START_EFER = 200, START_CR0 = 208,
    START_CR3 = 216, START_CR4 = 224, START_PAT = 232,
};

TLFS_INLINE void start_segment(uint32_t vp, unsigned offset, uint64_t base, uint32_t limit,
                               uint16_t selector, uint16_t attributes)
{
    store(INPUT(vp) + offset, base);
    store(INPUT(vp) + offset + 8, limit | (uint64_t)selector << 32 | (uint64_t)attributes << 48);
}

/*
 * Prepares the start of VP1 at the program entry with the 64 bit state of VP0. The test needs
 * .startup = true. On arrival VP1 keeps RSP, RFLAGS, the GDTR and IDTR limits and bases and
 * the CS, DS, ES and SS selectors in state->dump[0] to [9].
 */
TLFS_INLINE void start_input(uint32_t vp)
{
    store(INPUT(vp), PARTITION_SELF);
    store(INPUT(vp) + 8, 1);
    store(INPUT(vp) + START_RIP, TLFS_DATA->start_vp1);
    store(INPUT(vp) + START_RSP, TLFS_PROGRAM_STACK1 + TLFS_STATE_PAGE - 8);
    store(INPUT(vp) + START_RFLAGS, 2);
    start_segment(vp, START_CS, 0, UINT32_MAX, 0x08, 0xa09b);
    start_segment(vp, START_DS, 0, UINT32_MAX, 0x10, 0xc093);
    start_segment(vp, START_ES, 0, UINT32_MAX, 0x10, 0xc093);
    start_segment(vp, START_FS, 0, UINT32_MAX, 0x10, 0xc093);
    start_segment(vp, START_GS, 0, UINT32_MAX, 0x10, 0xc093);
    start_segment(vp, START_SS, 0, UINT32_MAX, 0x10, 0xc093);
    start_segment(vp, START_TR, 0, 0xffff, 0x18, 0x8b);
    start_segment(vp, START_LDTR, 0, 0xffff, 0, 0x82);
    store(INPUT(vp) + START_IDTR, UINT64_C(0xfff) << 48);
    store(INPUT(vp) + START_IDTR + 8, TLFS_STATE_IDT);
    store(INPUT(vp) + START_GDTR, UINT64_C(87) << 48);
    store(INPUT(vp) + START_GDTR + 8, TLFS_STATE_GDT);
    store(INPUT(vp) + START_EFER, 0xd00);
    store(INPUT(vp) + START_CR0, 0x80010033);
    store(INPUT(vp) + START_CR3, read_cr3());
    store(INPUT(vp) + START_CR4, read_cr4());
    store(INPUT(vp) + START_PAT, UINT64_C(0x0007040600070406));
}

TLFS_INLINE uint64_t start_vp1(uint32_t vp)
{
    return hypercall(CALL_START_VP, INPUT(vp), 0);
}

/* Enables the EOI assist at PAGE(0) of the calling VP. */
#define ENABLE_ASSIST() do { \
    SHARED[ASSIST_PAGE(vp)] = PAGE(0); \
    wrmsr(MSR_ASSIST, PAGE(0) | ENABLE); \
} while (0)
#define NO_EOI_REQUIRED() (load32(PAGE(0)) & 1)

#endif
