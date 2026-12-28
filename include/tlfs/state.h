/* SPDX-License-Identifier: Apache-2.0 */
#ifndef TLFS_STATE_H
#define TLFS_STATE_H

#include <stdbool.h>
#include "tlfs/guest.h"

enum tlfs_state_case {
    TLFS_HYPERCALL_LIFECYCLE, TLFS_OS_ID_SHARED, TLFS_CLOCK_PROGRESS,
    TLFS_SINT_DEFAULT, TLFS_TIMER_DEFAULT, TLFS_CLOCK_READ_ONLY,
    TLFS_HYPERCALL_SHARED, TLFS_HYPERCALL_LOCK, TLFS_SYNIC_DEFAULT,
    TLFS_SINT_LOCAL, TLFS_TIMER_AUTOENABLE, TLFS_TIMER_STOP,
    TLFS_TIMER_ONESHOT, TLFS_TIMER_PERIODIC, TLFS_REFERENCE_TSC,
    TLFS_SPIN_WAIT, TLFS_FLUSH_SPACE, TLFS_FLUSH_LIST,
    TLFS_SYNIC_VERSION, TLFS_SYNIC_VERSION_READ_ONLY, TLFS_SYNIC_PAGE_DEFAULT,
    TLFS_SYNIC_PAGE_LOCAL, TLFS_EOM_READ, TLFS_TIMER_DIRECT,
    TLFS_SINT_AUTO_EOI, TLFS_TPR_ALIAS, TLFS_EOI_WRITE_ONLY,
    TLFS_VP_RUNTIME, TLFS_TSC_PAGE_CONTROL,
    TLFS_INPUT_RESERVED, TLFS_INPUT_CODE, TLFS_INPUT_SIMPLE_REPS,
    TLFS_INPUT_ZERO_REPS, TLFS_INPUT_START_INDEX, TLFS_INPUT_RESUME,
    TLFS_INPUT_VARIABLE_HEADER, TLFS_INPUT_ALIGNMENT, TLFS_INPUT_PAGE_SPAN,
    TLFS_INPUT_GPA_RANGE, TLFS_HYPERCALL_USER, TLFS_HYPERCALL_REAL_MODE,
    TLFS_IPI_SELF, TLFS_IPI_REMOTE, TLFS_IPI_VECTOR,
    TLFS_IPI_RESERVED, TLFS_IPI_EX_SPARSE, TLFS_IPI_EX_ALL,
    TLFS_IPI_EX_FORMAT, TLFS_FLUSH_SPACE_EX, TLFS_FLUSH_LIST_EX,
    TLFS_POST_MESSAGE, TLFS_SIGNAL_EVENT, TLFS_CRASH_PARAMETERS,
    TLFS_CRASH_CONTROL, TLFS_CRASH_NOTIFY, TLFS_GUEST_IDLE,
    TLFS_PROGRAM,
};

/* Guest RAM. The first 2 MiB are identity mapped for long mode scenarios. */
enum {
    TLFS_STATE_PAGE = 4096,
    TLFS_STATE_VPS = 2,
    TLFS_STATE_VECTORS = 16,
    TLFS_STATE_BASE = 0x10000,
    TLFS_STATE_PT = TLFS_STATE_BASE + 3 * TLFS_STATE_PAGE,
    TLFS_STATE_IDT = TLFS_STATE_BASE + 5 * TLFS_STATE_PAGE,
    TLFS_STATE_GDT = TLFS_STATE_BASE + 6 * TLFS_STATE_PAGE,
    TLFS_STATE_TSS = TLFS_STATE_GDT + 256,
    TLFS_STATE_IVT = TLFS_STATE_GDT + 512,
    TLFS_STATE_IDT32 = TLFS_STATE_GDT + TLFS_STATE_PAGE / 2,
    /* Each VP has its own part of the stack page, VP0 at the top. */
    TLFS_STATE_STACK = TLFS_STATE_BASE + 8 * TLFS_STATE_PAGE,
    TLFS_STATE_STACK_SIZE = TLFS_STATE_PAGE / TLFS_STATE_VPS,
    TLFS_STATE_DATA = TLFS_STATE_STACK,
    TLFS_STATE_SCRATCH = TLFS_STATE_DATA + TLFS_STATE_PAGE,
    TLFS_STATE_SCRATCH_PAGES = 6,
    TLFS_STATE_CODE = TLFS_STATE_SCRATCH + TLFS_STATE_SCRATCH_PAGES * TLFS_STATE_PAGE,
    TLFS_STATE_CODE_SIZE = 4 * TLFS_STATE_PAGE,
    /* Guest RAM ends here. Programs use the pages after the scratch pages, see program.h. */
    TLFS_STATE_SIZE = 64 * TLFS_STATE_PAGE,
    TLFS_STATE_GP_PORT = TLFS_EXIT_PORT + 1,
    TLFS_STATE_FAULT_PORT = TLFS_EXIT_PORT + 2,
    /* The VP continues after the OUT once every other unfinished VP has run. */
    TLFS_STATE_YIELD_PORT = TLFS_EXIT_PORT + 3,
    /* AL names a service that the provider performs before the VP continues. */
    TLFS_STATE_HOST_PORT = TLFS_EXIT_PORT + 4,
    TLFS_STATE_VECTOR = 0x40,
};

/* CPUID 0x40000003 EAX privileges. */
#define TLFS_ACCESS_VP_RUNTIME (1U << 0)
#define TLFS_ACCESS_CLOCK (1U << 1)
#define TLFS_ACCESS_SYNIC (1U << 2)
#define TLFS_ACCESS_TIMER (1U << 3)
#define TLFS_ACCESS_APIC (1U << 4)
#define TLFS_ACCESS_RESET (1U << 7)
#define TLFS_ACCESS_TSC_PAGE (1U << 9)
#define TLFS_ACCESS_GUEST_IDLE (1U << 10)
#define TLFS_ACCESS_FREQUENCY (1U << 11)
#define TLFS_ACCESS_REENLIGHTENMENT (1U << 13)
/* CPUID 0x40000003 EBX privileges. */
#define TLFS_ACCESS_CREATE_PARTITIONS (1U << 0)
#define TLFS_ACCESS_PARTITION_ID (1U << 1)
#define TLFS_ACCESS_MEMORY_POOL (1U << 2)
#define TLFS_ACCESS_POST_MESSAGES (1U << 4)
#define TLFS_ACCESS_SIGNAL_EVENTS (1U << 5)
#define TLFS_ACCESS_CREATE_PORT (1U << 6)
#define TLFS_ACCESS_CONNECT_PORT (1U << 7)
#define TLFS_ACCESS_STATS (1U << 8)
#define TLFS_ACCESS_DEBUGGING (1U << 11)
#define TLFS_ACCESS_CPU_MANAGEMENT (1U << 12)
#define TLFS_ACCESS_VP_REGISTERS (1U << 17)
#define TLFS_ACCESS_EXTENDED_CALLS (1U << 20)
#define TLFS_ACCESS_START_VP (1U << 21)
/* CPUID 0x40000003 EDX features. */
#define TLFS_FEATURE_XMM_INPUT (1U << 4)
#define TLFS_FEATURE_GUEST_IDLE (1U << 5)
#define TLFS_FEATURE_FREQUENCY (1U << 8)
#define TLFS_FEATURE_CRASH_MSRS (1U << 10)
#define TLFS_FEATURE_NPIEP (1U << 12)
#define TLFS_FEATURE_EXTENDED_RANGES (1U << 14)
#define TLFS_FEATURE_XMM_OUTPUT (1U << 15)
#define TLFS_FEATURE_SINT_POLLING (1U << 17)
#define TLFS_FEATURE_HYPERCALL_LOCK (1U << 18)
#define TLFS_FEATURE_DIRECT_TIMERS (1U << 19)
#define TLFS_FEATURE_UNHALTED_TIMER (1U << 23)
/* Hypercalls that require a CPUID 0x40000004 recommendation. */
#define TLFS_CALL_FLUSH (1U << 0)
#define TLFS_CALL_SPIN_WAIT (1U << 1)
#define TLFS_CALL_CLUSTER_IPI (1U << 2)
#define TLFS_CALL_EX_MASKS (1U << 3)
#define TLFS_CALL_SWITCH_SPACE (1U << 4)
/* HvRetargetDeviceInterrupt has no recommendation. The test must handle its absence. */
#define TLFS_CALL_RETARGET (1U << 5)

enum tlfs_state_mode {
    TLFS_STATE_LONG,
    /* Flat 32 bit code without paging. */
    TLFS_STATE_PROTECTED,
    /* Segment bases are the selectors shifted left by four bits. */
    TLFS_STATE_REAL,
};

enum tlfs_connection {
    TLFS_CONNECTION_NONE, TLFS_CONNECTION_MESSAGE, TLFS_CONNECTION_EVENT,
    /* Message connection for tests of the parameter checks, which must be in the hypervisor. */
    TLFS_CONNECTION_CHECKED_MESSAGE,
};
#define TLFS_CONNECTION_ID 0x10

struct tlfs_parent;
struct parent_message;

struct tlfs_state_setup {
    enum tlfs_state_case scenario;
    uint32_t privileges;
    uint32_t call_privileges;
    uint32_t features;
    uint32_t hypercalls;
    unsigned vps;
    enum tlfs_state_mode mode;
    /* The VPs have local APICs that accept fixed interrupts. */
    bool lapic;
    /* The identity mapped pages allow user mode access. */
    bool user;
    /* CPUID 0x40000003 EAX, EBX and EDX bits that must stay clear and be enforced. */
    uint32_t withheld;
    uint32_t withheld_calls;
    uint32_t withheld_features;
    /* The provider creates the connection TLFS_CONNECTION_ID from the guest to the parent. */
    enum tlfs_connection connection;
    /* The test depends on the overlay semantics of the SIM and SIEF pages. */
    bool synic_overlay;
    /* VP1 waits until the guest starts it. */
    bool startup;
    /* The VPs offer VMX with enlightened VMCSs, see include/tlfs/nested.h. */
    bool nested;
    /* Parent side of a program on MSHV, see include/tlfs/parent.h. */
    test_result_t (*prepare)(struct tlfs_parent *parent);
    test_result_t (*call)(struct tlfs_parent *parent, unsigned vp, unsigned code);
    test_result_t (*message)(struct tlfs_parent *parent, unsigned vp,
                             const struct parent_message *message);
    /* Guest code of TLFS_PROGRAM and the file that holds it. */
    const uint8_t *program, *program_end, *program_entry;
    const char *file;
};

/* Initial VP state. RDI holds the VP index for the long mode entry. */
struct tlfs_state_entry {
    uint64_t rip, rsp, rdi, cr0, cr3, cr4, efer, gdt, idt;
    uint16_t gdt_limit, idt_limit, code, data;
    enum tlfs_state_mode mode;
};

/* Input and output of paging32(). */
struct tlfs_paging32 {
    uint32_t cr3, cr4;
    /* Reads address, writes value to entry, runs the action and reads address again. */
    uint32_t address, entry, value;
    /* CR4 bits that the action toggles, or zero to call the hypercall page with regs32. */
    uint32_t toggle;
    uint32_t before, after;
    uint32_t saved_cr3, saved_cr4, saved_efer;
};

/* Guest state of one VP. Guest exception and interrupt handlers address it through GS. */
struct tlfs_state {
    uint32_t status;
    uint32_t step;
    uint32_t missing_leaf;
    uint32_t missing_register;
    uint64_t actual;
    uint64_t expected;
    uint64_t gp_resume;
    uint64_t interrupt_time;
    volatile uint32_t interrupts;
    volatile uint32_t in_service;
    /* Written by the provider for each crash notification that the parent receives. */
    volatile uint32_t crash_notifications;
    uint64_t crash[TLFS_HV_CRASH_PARAMETERS];
    /* The fields below belong to TLFS_PROGRAM. */
    uint32_t line;
    uint32_t relation;
    volatile uint64_t resume;
    volatile uint32_t fault;
    uint32_t fault_code;
    uint64_t fault_address;
    uint64_t user_rip, user_rsp;
    /* How the interrupt handler ends an interrupt, see enum tlfs_eoi. */
    volatile uint32_t eoi;
    volatile uint32_t nmis;
    /* Single steps. The trap handler clears RFLAGS.TF outside of the hypercall page. */
    volatile uint32_t steps;
    volatile uint32_t assisted;
    volatile uint8_t vectors[TLFS_STATE_VECTORS];
    volatile uint64_t interrupt_tsc;
    uint64_t dump[14];
    uint32_t far32[2];
    uint32_t page32;
    uint32_t regs32[7];
    struct tlfs_paging32 paging32;
    /* Guest address of a function that runs before each EOI, see TLFS_HANDLER(). */
    volatile uint64_t handler;
    volatile uint32_t arrived;
    /* General purpose registers of the nested guest, in the order of their encoding. */
    uint64_t nested[16];
    /* RFLAGS after a failed VM entry, otherwise zero, and whether the VMCS was launched. */
    uint64_t entry_flags;
    uint32_t launched;
    /* Clean fields that the next VM entry may leave set. */
    uint32_t clean;
};

struct tlfs_state_data {
    volatile enum tlfs_state_case scenario;
    uint32_t privileges;
    uint32_t call_privileges;
    uint32_t features;
    uint32_t hypercalls;
    struct tlfs_state vp[TLFS_STATE_VPS];
    uint32_t withheld;
    uint32_t withheld_calls;
    uint32_t withheld_features;
    uint32_t vps;
    uint64_t program, trap, start, start_vp1;
    /* Free for communication between the VPs of a program and with the provider. */
    volatile uint64_t shared[16];
};

/* Provider hook. Runs VP index vp until its next OUT to a state port. */
typedef test_result_t (*tlfs_state_run)(void *context, unsigned vp, unsigned *port,
                                        uint8_t *value);

test_result_t tlfs_run_state(enum tlfs_state_case scenario);
/* Runs setup.program on setup.vps VPs at the same time, one VP by default. */
test_result_t tlfs_run_program(struct tlfs_state_setup setup);
/* Provider hook. Prepares the guest, starts the VPs and calls tlfs_schedule_state. */
test_result_t tlfs_execute_state(const struct tlfs_state_setup *setup);
test_result_t tlfs_prepare_state(void *memory, const struct tlfs_state_setup *setup,
                                 struct tlfs_state_entry entry[TLFS_STATE_VPS]);
/* Runs the VPs in index order until each exits. A VP that yields runs again in the next round. */
test_result_t tlfs_schedule_state(void *memory, unsigned vps, tlfs_state_run run, void *context);
test_result_t tlfs_prepare_program(void *memory, const struct tlfs_state_setup *setup,
                                   struct tlfs_state_entry entry[TLFS_STATE_VPS]);
/* Runs every VP on its own thread. A VP that does not finish in time fails the test. */
test_result_t tlfs_schedule_program(void *memory, const struct tlfs_state_setup *setup,
                                    tlfs_state_run run, void *context);
/* True when the current thread must leave the VP because the test is over. */
bool tlfs_stopping(void);
void tlfs_report_reset(void *memory);
void tlfs_report_crash(void *memory, unsigned vp,
                       const uint64_t parameters[TLFS_HV_CRASH_PARAMETERS]);

#endif
