/* SPDX-License-Identifier: Apache-2.0 */
/* Runs TLFS guest programs on one or more VPs at the same time. */
#include <errno.h>
#include <inttypes.h>
#include <pthread.h>
#include <signal.h>
#include <stdatomic.h>
#include <string.h>
#include <time.h>

#define RIG_TAG "tlfs"
#include "tlfs/program.h"

#define KERNEL_CODE 0x08
#define KERNEL_DATA 0x10
#define PROTECTED_CODE 0x20
#define USER_CODE 0x28
#define USER_DATA 0x30
#define TSS_SELECTOR(vp) (0x38 + 16 * (vp))
#define GDT_ENTRIES 11
#define TSS_LIMIT 103
#define TSS_OFFSET(vp) (256 + 128 * (vp))
#define VECTOR_DB 1
#define VECTOR_NMI 2
#define RFLAGS_TF UINT64_C(0x100)
#define VECTOR_SPURIOUS 0xff
#define STUB_SIZE 16
#define EXIT_SIGNAL SIGUSR1
#define PROGRAM_SECONDS 30
#define RECOMMENDATIONS UINT32_C(0x40000004)

_Static_assert(TLFS_PROGRAM_HEAP + TLFS_PROGRAM_HEAP_PAGES * TLFS_STATE_PAGE <=
               TLFS_STATE_BASE + TLFS_STATE_SIZE, "TLFS program pages must fit in guest RAM");
_Static_assert(sizeof(struct tlfs_state_data) <= TLFS_STATE_PAGE,
               "TLFS guest state must fit in its page");

enum { EAX, EBX, ECX, EDX };

struct trap_frame {
    uint64_t r15, r14, r13, r12, r11, r10, r9, r8, rbp, rdi, rsi, rdx, rcx, rbx, rax;
    uint64_t vector, code, rip, cs, rflags, rsp, ss;
};

#define TRAP_CODE __attribute__((used, noinline, no_stack_protector, section("tlfs_program_trap")))

TLFS_GUEST_CODE TRAP_CODE static void program_trap(struct trap_frame *frame)
{
    struct tlfs_state *state;
    uint32_t lo, hi, vector = (uint32_t)frame->vector;
    __asm__ volatile ("rdmsr" : "=a"(lo), "=d"(hi) : "c"(UINT32_C(0xc0000101)));
    state = (void *)(uintptr_t)((uint64_t)hi << 32 | lo);
    if (vector == VECTOR_NMI) {
        ++state->nmis;
        if (state->handler)
            ((void (*)(struct tlfs_state *, uint32_t))(uintptr_t)state->handler)(state, vector);
        return;
    }
    if (vector == VECTOR_DB && !state->resume) {
        ++state->steps;
        if (frame->rip - TLFS_HYPERCALL_PAGE >= TLFS_STATE_PAGE)
            frame->rflags &= ~RFLAGS_TF;
        return;
    }
    if (vector < 32) {
        uint64_t address;
        __asm__ volatile ("mov %%cr2, %0" : "=r"(address));
        state->fault = vector;
        state->fault_code = (uint32_t)frame->code;
        state->fault_address = address;
        if (state->resume) {
            frame->rip = state->resume;
            state->resume = 0;
            return;
        }
        state->actual = vector;
        state->expected = frame->rip;
        exit_guest(state, TLFS_UNEXPECTED_FAULT);
    }
    if (vector == TLFS_PROGRAM_USER_EXIT) {
        frame->rip = state->user_rip;
        frame->rsp = state->user_rsp;
        frame->cs = KERNEL_CODE;
        frame->ss = KERNEL_DATA;
        return;
    }
    if (vector == VECTOR_SPURIOUS)
        return;
    state->interrupt_tsc = rdtsc();
    state->vectors[state->interrupts % TLFS_STATE_VECTORS] = (uint8_t)vector;
    state->in_service = apic_in_service(vector);
    if (state->handler)
        ((void (*)(struct tlfs_state *, uint32_t))(uintptr_t)state->handler)(state, vector);
    if (state->eoi == TLFS_EOI_ASSIST) {
        uint8_t assisted;
        uint64_t page = SHARED[ASSIST_PAGE(state != &TLFS_DATA->vp[0])];
        __asm__ volatile ("btrl $0, %1; setc %0"
                          : "=q"(assisted), "+m"(*(volatile uint32_t *)(uintptr_t)page)
                          :: "cc", "memory");
        if (assisted)
            ++state->assisted;
        else
            wrmsr(MSR_EOI, 0);
    } else if (state->eoi == TLFS_EOI_MSR) {
        wrmsr(MSR_EOI, 0);
    } else if (state->eoi == TLFS_EOI_APIC && state->in_service) {
        /* AutoEOI leaves the vector out of service. */
        apic_write(APIC_EOI, 0);
    }
    ++state->interrupts;
}

/* One entry of STUB_SIZE bytes for each vector, followed by the common path. */
TLFS_GUEST_CODE
__attribute__((used, naked, no_stack_protector, section("tlfs_program_entry")))
static void program_entry(void)
{
    __asm__ volatile (".set vector, 0\n\t"
                      ".rept 256\n\t"
                      ".balign 16\n\t"
                      ".if vector != 8 && (vector < 10 || vector > 14) && vector != 17 && "
                      "vector != 21 && vector != 29 && vector != 30\n\t"
                      "pushq $0\n\t"
                      ".endif\n\t"
                      "pushq $vector\n\t"
                      "jmp 1f\n\t"
                      ".set vector, vector + 1\n\t"
                      ".endr\n"
                      "1:\n\t"
                      "push %%rax; push %%rbx; push %%rcx; push %%rdx\n\t"
                      "push %%rsi; push %%rdi; push %%rbp; push %%r8\n\t"
                      "push %%r9; push %%r10; push %%r11; push %%r12\n\t"
                      "push %%r13; push %%r14; push %%r15\n\t"
                      "cld\n\t"
                      "mov %%rsp, %%rdi\n\t"
                      "mov %%rsp, %%rbx\n\t"
                      "and $-16, %%rsp\n\t"
                      "call *%c0\n\t"
                      "mov %%rbx, %%rsp\n\t"
                      "pop %%r15; pop %%r14; pop %%r13; pop %%r12\n\t"
                      "pop %%r11; pop %%r10; pop %%r9; pop %%r8\n\t"
                      "pop %%rbp; pop %%rdi; pop %%rsi; pop %%rdx\n\t"
                      "pop %%rcx; pop %%rbx; pop %%rax\n\t"
                      "add $16, %%rsp\n\t"
                      "iretq"
                      :: "i"(TLFS_STATE_DATA + offsetof(struct tlfs_state_data, trap)));
}

#define NEED(result, leaf, reg, want, have) do { \
    state->missing_leaf = (leaf); \
    state->missing_register = (reg); \
    state->expected = (want); \
    state->actual = (have); \
    exit_guest(state, (result)); \
} while (0)

TLFS_GUEST_CODE
__attribute__((used, noinline, no_stack_protector, section("tlfs_program_start")))
static void program_start(uint32_t vp)
{
    struct tlfs_state_data *data = TLFS_DATA;
    struct tlfs_state *state = &data->vp[vp];
    uint32_t features[4], recommended[4];
    wrmsr(UINT32_C(0xc0000101), (uintptr_t)state);
    __asm__ volatile ("ltr %0" :: "r"((uint16_t)TSS_SELECTOR(vp)));
    cpuid(TLFS_HV_CPUID_FEATURES, features);
    if (~features[EAX] & data->privileges)
        NEED(TLFS_FEATURE_MISSING, TLFS_HV_CPUID_FEATURES, EAX, data->privileges, features[EAX]);
    if (~features[EBX] & data->call_privileges)
        NEED(TLFS_FEATURE_MISSING, TLFS_HV_CPUID_FEATURES, EBX, data->call_privileges,
             features[EBX]);
    if (~features[EDX] & data->features)
        NEED(TLFS_FEATURE_MISSING, TLFS_HV_CPUID_FEATURES, EDX, data->features, features[EDX]);
    if (features[EAX] & data->withheld)
        NEED(TLFS_FEATURE_PRESENT, TLFS_HV_CPUID_FEATURES, EAX, data->withheld, features[EAX]);
    if (features[EBX] & data->withheld_calls)
        NEED(TLFS_FEATURE_PRESENT, TLFS_HV_CPUID_FEATURES, EBX, data->withheld_calls,
             features[EBX]);
    if (features[EDX] & data->withheld_features)
        NEED(TLFS_FEATURE_PRESENT, TLFS_HV_CPUID_FEATURES, EDX, data->withheld_features,
             features[EDX]);
    cpuid(RECOMMENDATIONS, recommended);
    /* Bits 1 and 2 recommend the hypercall for local and remote flushes. */
    if ((data->hypercalls & TLFS_CALL_FLUSH) && !(recommended[EAX] & (data->vps > 1 ? 4 : 6)))
        NEED(TLFS_NOT_RECOMMENDED, RECOMMENDATIONS, EAX, 6, recommended[EAX]);
    if ((data->hypercalls & TLFS_CALL_SPIN_WAIT) && recommended[EBX] == UINT32_MAX)
        NEED(TLFS_NOT_RECOMMENDED, RECOMMENDATIONS, EBX, UINT32_MAX, recommended[EBX]);
    if ((data->hypercalls & TLFS_CALL_CLUSTER_IPI) && !(recommended[EAX] & 0x400))
        NEED(TLFS_NOT_RECOMMENDED, RECOMMENDATIONS, EAX, 0x400, recommended[EAX]);
    if ((data->hypercalls & TLFS_CALL_EX_MASKS) && !(recommended[EAX] & 0x800))
        NEED(TLFS_NOT_RECOMMENDED, RECOMMENDATIONS, EAX, 0x800, recommended[EAX]);
    if ((data->hypercalls & TLFS_CALL_SWITCH_SPACE) && !(recommended[EAX] & 1))
        NEED(TLFS_NOT_RECOMMENDED, RECOMMENDATIONS, EAX, 1, recommended[EAX]);
    ((void (*)(struct tlfs_state *, uint32_t))(uintptr_t)data->program)(state, vp);
    exit_guest(state, TLFS_COMPLETE);
}

/* First instructions of VP1 after HvStartVirtualProcessor. See start_input(). */
TLFS_GUEST_CODE
__attribute__((used, naked, no_stack_protector, section("tlfs_program_vp1")))
static void program_vp1(void)
{
    __asm__ volatile ("mov %[dump], %%ebx\n\t"
                      "mov %%rsp, (%%rbx)\n\t"
                      "pushf\n\t"
                      "popq 8(%%rbx)\n\t"
                      "sub $16, %%rsp\n\t"
                      "movq $0, (%%rsp)\n\t"
                      "sgdt (%%rsp)\n\t"
                      "movzwl (%%rsp), %%eax\n\t"
                      "mov %%rax, 16(%%rbx)\n\t"
                      "mov 2(%%rsp), %%rax\n\t"
                      "mov %%rax, 24(%%rbx)\n\t"
                      "sidt (%%rsp)\n\t"
                      "movzwl (%%rsp), %%eax\n\t"
                      "mov %%rax, 32(%%rbx)\n\t"
                      "mov 2(%%rsp), %%rax\n\t"
                      "mov %%rax, 40(%%rbx)\n\t"
                      "add $16, %%rsp\n\t"
                      "mov %%cs, %%rax\n\t"
                      "mov %%rax, 48(%%rbx)\n\t"
                      "mov %%ds, %%rax\n\t"
                      "mov %%rax, 56(%%rbx)\n\t"
                      "mov %%es, %%rax\n\t"
                      "mov %%rax, 64(%%rbx)\n\t"
                      "mov %%ss, %%rax\n\t"
                      "mov %%rax, 72(%%rbx)\n\t"
                      "mov $1, %%edi\n\t"
                      "jmp *%c[start]"
                      :: [dump] "i"(TLFS_STATE_DATA + offsetof(struct tlfs_state_data,
                                                              vp[1].dump)),
                         [start] "i"(TLFS_STATE_DATA + offsetof(struct tlfs_state_data, start)));
}

extern const uint8_t __start_tlfs_program_vp1[], __stop_tlfs_program_vp1[];
extern const uint8_t __start_tlfs_program_entry[], __stop_tlfs_program_entry[];
extern const uint8_t __start_tlfs_program_trap[], __stop_tlfs_program_trap[];
extern const uint8_t __start_tlfs_program_start[], __stop_tlfs_program_start[];

static struct tlfs_state_data *program_data(void *memory)
{
    return (void *)((uint8_t *)memory + TLFS_STATE_DATA - TLFS_STATE_BASE);
}

static void gate(uint64_t *idt, unsigned vector, uint64_t handler)
{
    uint64_t type = vector == TLFS_PROGRAM_USER_EXIT ? 0xee : 0x8e;
    /* IST 1 keeps handlers away from the red zone of the interrupted code. */
    idt[2 * vector] = (handler & 0xffff) | (uint64_t)KERNEL_CODE << 16 | UINT64_C(1) << 32 |
                      type << 40 | (handler >> 16 & 0xffff) << 48;
    idt[2 * vector + 1] = handler >> 32;
}

test_result_t tlfs_prepare_program(void *memory, const struct tlfs_state_setup *setup,
                                   struct tlfs_state_entry entry[TLFS_STATE_VPS])
{
    enum { ENTRY, TRAP, START, VP1, PROGRAM, SECTIONS };
    const uint8_t *start[] = {__start_tlfs_program_entry, __start_tlfs_program_trap,
                              __start_tlfs_program_start, __start_tlfs_program_vp1,
                              setup->program};
    const uint8_t *stop[] = {__stop_tlfs_program_entry, __stop_tlfs_program_trap,
                             __stop_tlfs_program_start, __stop_tlfs_program_vp1,
                             setup->program_end};
    uint8_t *base = memory;
    uint64_t address[SECTIONS], next = TLFS_PROGRAM_CODE;
    for (unsigned i = 0; i < SECTIONS; ++i) {
        address[i] = next;
        next = (next + (uint64_t)(stop[i] - start[i]) + 15) & ~UINT64_C(15);
    }
    if (next > TLFS_PROGRAM_CODE + TLFS_PROGRAM_CODE_SIZE)
        TINFRA("TLFS program is too large: %" PRIu64 " bytes", next - TLFS_PROGRAM_CODE);
    for (unsigned i = 0; i < SECTIONS; ++i)
        memcpy(base + address[i] - TLFS_STATE_BASE, start[i], (size_t)(stop[i] - start[i]));

    uint64_t *idt = (void *)(base + TLFS_STATE_IDT - TLFS_STATE_BASE);
    for (unsigned vector = 0; vector < 256; ++vector)
        gate(idt, vector, address[ENTRY] + vector * STUB_SIZE);
    uint64_t *gdt = (void *)(base + TLFS_STATE_GDT - TLFS_STATE_BASE);
    gdt[KERNEL_CODE / 8] = UINT64_C(0x00af9b000000ffff);
    gdt[KERNEL_DATA / 8] = UINT64_C(0x00cf93000000ffff);
    gdt[PROTECTED_CODE / 8] = UINT64_C(0x00cf9b000000ffff);
    gdt[USER_CODE / 8] = UINT64_C(0x00affb000000ffff);
    gdt[USER_DATA / 8] = UINT64_C(0x00cff3000000ffff);
    for (unsigned vp = 0; vp < TLFS_STATE_VPS; ++vp) {
        uint64_t tss = TLFS_STATE_GDT + TSS_OFFSET(vp);
        uint64_t stack = TLFS_PROGRAM_IST + (vp + 1) * TLFS_STATE_PAGE / TLFS_STATE_VPS;
        uint8_t *segment = base + tss - TLFS_STATE_BASE;
        gdt[TSS_SELECTOR(vp) / 8] = TSS_LIMIT | (tss & 0xffffff) << 16 | UINT64_C(0x89) << 40 |
                                    (tss >> 24 & 0xff) << 56;
        gdt[TSS_SELECTOR(vp) / 8 + 1] = tss >> 32;
        memset(segment, 0, TSS_LIMIT + 1);
        memcpy(segment + 4, &stack, sizeof(stack));
        memcpy(segment + 36, &stack, sizeof(stack));
        segment[102] = TSS_LIMIT + 1;
    }

    uint64_t *pml4 = memory, *pdpt = pml4 + 512, *pd = pdpt + 512;
    uint64_t *apic = (void *)(base + 4 * TLFS_STATE_PAGE);
    uint64_t user = setup->user ? PTE_USER : 0;
    pml4[0] = (TLFS_STATE_BASE + TLFS_STATE_PAGE) | PTE_RW | user;
    pdpt[0] = (TLFS_STATE_BASE + 2 * TLFS_STATE_PAGE) | PTE_RW | user;
    pdpt[TLFS_PROGRAM_APIC >> 30] = (TLFS_STATE_BASE + 4 * TLFS_STATE_PAGE) | PTE_RW;
    pd[0] = PTE_LARGE | PTE_RW | user;
    pd[TLFS_PROGRAM_WINDOW >> 21] = TLFS_STATE_PT | PTE_RW | user;
    apic[TLFS_PROGRAM_APIC >> 21 & 511] = TLFS_PROGRAM_APIC | 0x9b;

    struct tlfs_state_data *data = program_data(memory);
    memset(data, 0, sizeof(*data));
    data->scenario = setup->scenario;
    data->privileges = setup->privileges;
    data->call_privileges = setup->call_privileges;
    data->features = setup->features;
    data->hypercalls = setup->hypercalls;
    data->withheld = setup->withheld;
    data->withheld_calls = setup->withheld_calls;
    data->withheld_features = setup->withheld_features;
    data->vps = setup->vps;
    data->program = address[PROGRAM] + (uint64_t)(setup->program_entry - setup->program);
    data->trap = address[TRAP];
    data->start = address[START];
    data->start_vp1 = address[VP1];
    for (unsigned vp = 0; vp < TLFS_STATE_VPS; ++vp) {
        uint64_t stack = vp ? TLFS_PROGRAM_STACK1 + TLFS_STATE_PAGE : TLFS_STATE_STACK;
        entry[vp] = (struct tlfs_state_entry){
            .rip = address[START], .rsp = stack - 8, .rdi = vp, .cr0 = 0x80010033,
            /* PAE, PGE, OSFXSR and OSXMMEXCPT. EFER enables long mode and NX. */
            .cr3 = TLFS_STATE_BASE, .cr4 = 0x6a0, .efer = 0xd00,
            .gdt = TLFS_STATE_GDT, .idt = TLFS_STATE_IDT, .gdt_limit = GDT_ENTRIES * 8 - 1,
            .idt_limit = 256 * 16 - 1, .code = KERNEL_CODE, .data = KERNEL_DATA,
            .mode = TLFS_STATE_LONG,
        };
    }
    return TEST_PASS;
}

static test_result_t finish_program(void *memory, const struct tlfs_state_setup *setup,
                                    unsigned vp, unsigned port)
{
    static const char *const registers[] = {"EAX", "EBX", "ECX", "EDX"};
    static const char *const relations[] = {"==", "!=", "<", "<=", ">", ">="};
    const struct tlfs_state *state = &program_data(memory)->vp[vp];
    const char *reg = registers[state->missing_register & 3];
    const char *file = strrchr(setup->file, '/');
    file = file ? file + 1 : setup->file;
    if (port != TLFS_EXIT_PORT)
        TINFRA("unexpected TLFS guest I/O port 0x%x", port);
    switch (state->status) {
    case TLFS_COMPLETE:
        return TEST_PASS;
    case TLFS_CHECK_FAILED:
        TFAIL("%s:%u VP%u: actual=0x%" PRIx64 " expected %s 0x%" PRIx64, file, state->line, vp,
              state->actual, relations[state->relation % 6], state->expected);
    case TLFS_FAULT_MISSING:
        TFAIL("%s:%u VP%u: expected exception %" PRIu64 ", the access completed", file,
              state->line, vp, state->expected);
    case TLFS_WRONG_FAULT:
        TFAIL("%s:%u VP%u: exception %" PRIu64 " expected %" PRIu64, file, state->line, vp,
              state->actual, state->expected);
    case TLFS_UNEXPECTED_FAULT:
        TFAIL("%s VP%u: unexpected exception %" PRIu64 " code=0x%x address=0x%" PRIx64
              " RIP=code+0x%" PRIx64, file, vp, state->actual, state->fault_code,
              state->fault_address, state->expected - TLFS_PROGRAM_CODE);
    case TLFS_WAIT_TIMEOUT:
        TFAIL("%s:%u VP%u: the expected event did not happen, interrupts=%u", file, state->line,
              vp, state->interrupts);
    case TLFS_PEER_TIMEOUT:
        TFAIL("%s:%u VP%u: the other VP did not arrive", file, state->line, vp);
    case TLFS_FEATURE_MISSING:
        TSKIP("CPUID 0x%x %s=0x%" PRIx64 " lacks 0x%" PRIx64, state->missing_leaf, reg,
              state->actual, state->expected);
    case TLFS_FEATURE_PRESENT:
        TSKIP("CPUID 0x%x %s=0x%" PRIx64 " grants 0x%" PRIx64 " that the test needs withheld",
              state->missing_leaf, reg, state->actual, state->actual & state->expected);
    case TLFS_NOT_RECOMMENDED:
        TSKIP("CPUID 0x%x %s=0x%" PRIx64 " does not recommend the hypercall",
              state->missing_leaf, reg, state->actual);
    case TLFS_NOT_IMPLEMENTED:
        TSKIP("the hypervisor does not implement the hypercall used at %s:%u", file, state->line);
    case TLFS_UNSUPPORTED:
        TSKIP("unsupported configuration, see %s:%u", file, state->line);
    default:
        TINFRA("TLFS program exited without a result: status=%u", state->status);
    }
}

void tlfs_report_reset(void *memory)
{
    ++program_data(memory)->shared[SHARED_RESETS];
}

struct program_vp {
    pthread_t thread;
    tlfs_state_run run;
    void *context;
    unsigned vp, port;
    test_result_t result;
    atomic_bool done;
};

static atomic_bool stopping;

bool tlfs_stopping(void)
{
    return atomic_load(&stopping);
}

static void leave_vp(int signal)
{
    (void)signal;
}

static void *run_program_vp(void *argument)
{
    struct program_vp *vp = argument;
    uint8_t value = 0;
    do {
        vp->result = vp->run(vp->context, vp->vp, &vp->port, &value);
    } while (vp->result == TEST_PASS && vp->port == TLFS_STATE_YIELD_PORT && !tlfs_stopping());
    atomic_store(&vp->done, true);
    return NULL;
}

static bool expired(const struct timespec *deadline)
{
    struct timespec now;
    clock_gettime(CLOCK_MONOTONIC, &now);
    return now.tv_sec > deadline->tv_sec ||
           (now.tv_sec == deadline->tv_sec && now.tv_nsec >= deadline->tv_nsec);
}

test_result_t tlfs_schedule_program(void *memory, const struct tlfs_state_setup *setup,
                                    tlfs_state_run run, void *context)
{
    const struct timespec poll = {.tv_nsec = 1000000};
    struct program_vp vps[TLFS_STATE_VPS] = {0};
    bool finished[TLFS_STATE_VPS] = {false};
    unsigned started = 0, remaining = setup->vps;
    test_result_t result = TEST_PASS;
    struct sigaction action = {.sa_handler = leave_vp}, previous;
    struct timespec deadline;
    /* Without SA_RESTART the signal ends a blocked run ioctl. */
    if (sigaction(EXIT_SIGNAL, &action, &previous) != 0) {
        perror("sigaction");
        return TEST_INFRA;
    }
    atomic_store(&stopping, false);
    clock_gettime(CLOCK_MONOTONIC, &deadline);
    deadline.tv_sec += PROGRAM_SECONDS;
    for (; started < setup->vps; ++started) {
        vps[started].run = run;
        vps[started].context = context;
        vps[started].vp = started;
        int error = pthread_create(&vps[started].thread, NULL, run_program_vp, &vps[started]);
        if (error) {
            fprintf(stderr, "pthread_create: %s\n", strerror(error));
            result = TEST_INFRA;
            break;
        }
    }
    while (result == TEST_PASS && remaining) {
        for (unsigned i = 0; i < started && result == TEST_PASS; ++i) {
            if (finished[i] || !atomic_load(&vps[i].done))
                continue;
            finished[i] = true;
            --remaining;
            result = vps[i].result;
            if (result == TEST_PASS)
                result = finish_program(memory, setup, i, vps[i].port);
        }
        if (result != TEST_PASS || !remaining)
            break;
        if (expired(&deadline)) {
            for (unsigned i = 0; i < started; ++i)
                if (!finished[i])
                    printf("tlfs-fail VP%u did not finish within %u seconds, interrupts=%u\n", i,
                           PROGRAM_SECONDS, program_data(memory)->vp[i].interrupts);
            result = TEST_FAIL;
            break;
        }
        nanosleep(&poll, NULL);
    }
    atomic_store(&stopping, true);
    for (unsigned i = 0; i < started; ++i) {
        /* The signal can arrive before the run ioctl blocks, so repeat it. */
        while (!atomic_load(&vps[i].done)) {
            pthread_kill(vps[i].thread, EXIT_SIGNAL);
            nanosleep(&poll, NULL);
        }
        pthread_join(vps[i].thread, NULL);
    }
    sigaction(EXIT_SIGNAL, &previous, NULL);
    return result;
}

test_result_t tlfs_run_program(struct tlfs_state_setup setup)
{
    setup.scenario = TLFS_PROGRAM;
    setup.lapic = true;
    if (!setup.vps)
        setup.vps = 1;
    return tlfs_execute_state(&setup);
}
