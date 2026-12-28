/* SPDX-License-Identifier: Apache-2.0 */
#ifndef TLFS_PARENT_H
#define TLFS_PARENT_H

/*
 * Parent partition side of a guest program on MSHV. The setup of a test names up to three
 * functions:
 *
 *   .prepare  runs once before the VPs start, for example to install intercepts.
 *   .call     serves PARENT_CALL(code) of the guest. The VP is stopped behind the call.
 *   .message  receives every other message that stops a VP. The VP retries the instruction
 *             unless the function changes RIP, for example with parent_skip().
 *
 * The functions run on the thread of the VP, so both VPs can be in them at the same time.
 */

#include <inttypes.h>
#include <string.h>
#include <unistd.h>

#include "tlfs/mshv.h"
#include "tlfs/program.h"

enum { PARENT_PAGES = 4 };

struct tlfs_parent {
    int partition;
    int vps[TLFS_STATE_VPS];
    uint8_t *memory;
    struct tlfs_state_data *data;
    /* Pages mapped with parent_map(). */
    struct mshv_user_mem_region pages[PARENT_PAGES];
};

/* Stops the VP and calls the .call function with a code below 0x80. */
#define PARENT_CALL(code) host_call(TLFS_HOST_PARENT + (code))

enum parent_intercept_type {
    INTERCEPT_IO_PORT, INTERCEPT_MSR, INTERCEPT_CPUID, INTERCEPT_EXCEPTION,
    INTERCEPT_MSR_INDEX = 12,
};
enum { ACCESS_READ = 1, ACCESS_WRITE = 2, ACCESS_EXECUTE = 4 };

#define MESSAGE_UNMAPPED_GPA UINT32_C(0x80000000)
#define MESSAGE_GPA_INTERCEPT UINT32_C(0x80000001)
#define MESSAGE_INVALID_REGISTER UINT32_C(0x80000020)
#define MESSAGE_UNRECOVERABLE UINT32_C(0x80000021)
#define MESSAGE_IO_PORT UINT32_C(0x80010000)
#define MESSAGE_MSR UINT32_C(0x80010001)
#define MESSAGE_CPUID UINT32_C(0x80010002)
#define MESSAGE_EXCEPTION UINT32_C(0x80010003)
#define MESSAGE_EOI UINT32_C(0x80010004)
#define MESSAGE_REGISTER UINT32_C(0x80010006)

/* Bits of the execution state in the intercept header. */
enum {
    STATE_CPL = 3, STATE_CR0_PE = 1 << 2, STATE_CR0_AM = 1 << 3, STATE_EFER_LMA = 1 << 4,
    STATE_DEBUG_ACTIVE = 1 << 5, STATE_INTERRUPTION_PENDING = 1 << 6,
};

struct parent_memory_message {
    struct hv_x64_intercept_message_header header;
    uint32_t cache_type;
    uint8_t instruction_byte_count, access_info, tpr_priority, reserved;
    uint64_t gva, gpa;
    uint8_t instruction_bytes[16];
} __attribute__((packed));

struct parent_msr_message {
    struct hv_x64_intercept_message_header header;
    uint32_t msr, reserved;
    uint64_t rdx, rax;
} __attribute__((packed));

struct parent_cpuid_message {
    struct hv_x64_intercept_message_header header;
    uint64_t rax, rcx, rdx, rbx;
    uint64_t default_rax, default_rcx, default_rdx, default_rbx;
} __attribute__((packed));

struct parent_exception_message {
    struct hv_x64_intercept_message_header header;
    uint16_t vector;
    uint8_t error_code_valid, instruction_byte_count;
    uint32_t error_code;
    uint64_t parameter, reserved;
} __attribute__((packed));

struct parent_register_message {
    struct hv_x64_intercept_message_header header;
    uint8_t is_memory, reserved[3];
    uint32_t name;
    uint64_t value;
} __attribute__((packed));

struct parent_eoi_message {
    uint32_t vp_index, vector;
} __attribute__((packed));

/* Any message that stops a VP. Most of them start with the common intercept header. */
struct parent_message {
    uint32_t type;
    uint8_t size, flags, reserved[2];
    uint64_t sender;
    union {
        struct hv_x64_intercept_message_header header;
        struct hv_x64_io_port_intercept_message io;
        struct parent_memory_message memory;
        struct parent_msr_message msr;
        struct parent_cpuid_message cpuid;
        struct parent_exception_message exception;
        struct parent_register_message reg;
        struct hv_invalid_vp_register_message invalid;
        struct parent_eoi_message eoi;
        uint8_t payload[240];
    };
} __attribute__((packed, aligned(8)));

#define INSTRUCTION_LENGTH(message) ((message)->header.instruction_length_cr8 & 0xf)

/* Register names that include/mshv/mshv.h does not list. */
enum {
    REG_PENDING_INTERRUPTION = 0x00010002, REG_INTERRUPT_STATE = 0x00010003,
    REG_HYPERVISOR_VERSION = 0x00000100, REG_PRIVILEGES = 0x00000200, REG_FEATURES = 0x00000201,
    REG_LIMITS = 0x00000202, REG_HARDWARE_FEATURES = 0x00000203,
    REG_TSC_FREQUENCY = 0x00000240, REG_APIC_FREQUENCY = 0x00000241,
    REG_FP_MMX0 = 0x00030010, REG_FP_CONTROL = 0x00030018, REG_XMM_CONTROL = 0x00030019,
    REG_CR2 = 0x00040001, REG_CR8 = 0x00040004, REG_XFEM = 0x00040005,
    REG_DR0 = 0x00050000, REG_DR6 = 0x00050004, REG_DR7 = 0x00050005,
    REG_TSC = 0x00080000, REG_APIC_BASE = 0x00080003, REG_PAT = 0x00080004,
    REG_SYSENTER_CS = 0x00080005, REG_SYSENTER_EIP = 0x00080006, REG_SYSENTER_ESP = 0x00080007,
    REG_CSTAR = 0x0008000a, REG_MTRR_DEFAULT = 0x0008000e, REG_MTRR_BASE0 = 0x00080010,
    REG_MTRR_MASK0 = 0x00080040, REG_MTRR_FIX64K = 0x00080070, REG_DEBUG_CTL = 0x0008007d,
    REG_VP_RUNTIME = 0x00090000, REG_HYPERCALL = 0x00090001, REG_CLOCK = 0x00090004,
    REG_ICR = 0x00090011, REG_TPR = 0x00090012, REG_ASSIST = 0x00090013,
    REG_TSC_PAGE = 0x00090017, REG_SINT0 = 0x000a0000, REG_SCONTROL = 0x000a0010,
    REG_SVERSION = 0x000a0011, REG_SIEFP = 0x000a0012, REG_SIMP = 0x000a0013,
    REG_TIMER_CONFIG0 = 0x000b0000, REG_TIMER_COUNT0 = 0x000b0001, REG_YMM_HIGH0 = 0x000c0010,
    REG_CR_INTERCEPT = 0x000e0000, REG_CR0_MASK = 0x000e0001, REG_CR4_MASK = 0x000e0002,
};

/* Fields of the pending interruption register. */
enum {
    PENDING_INTERRUPT = 0, PENDING_NMI = 2, PENDING_EXCEPTION = 3, PENDING_SOFTWARE_INTERRUPT = 4,
    PENDING_PRIVILEGED_SOFTWARE_EXCEPTION = 5, PENDING_SOFTWARE_EXCEPTION = 6,
};
#define PENDING_ERROR_CODE(code) (UINT64_C(1) << 4 | (uint64_t)(code) << 32)
#define PENDING_LENGTH(length) ((uint64_t)(length) << 5)
#define PENDING(type, vector) (UINT64_C(1) | (uint64_t)(type) << 1 | (uint64_t)(vector) << 16)

/* Interrupt control of parent_assert(). */
enum {
    INTERRUPT_FIXED = 0, INTERRUPT_LOWEST_PRIORITY = 1, INTERRUPT_NMI = 4, INTERRUPT_INIT = 5,
    INTERRUPT_SIPI = 6, INTERRUPT_EXTERNAL = 7,
};
#define INTERRUPT_LEVEL (UINT64_C(1) << 32)
#define INTERRUPT_LOGICAL (UINT64_C(1) << 33)
#define INTERRUPT_NO_VECTOR UINT32_MAX

#define ACKNOWLEDGED 0x16
#define INVALID_SYNIC_STATE 0x18

/* Fails the test when the values differ. */
#define PARENT_EQ(got, want) do { \
    uint64_t got_ = (uint64_t)(got), want_ = (uint64_t)(want); \
    if (got_ != want_) \
        TFAIL("%s: actual=0x%" PRIx64 " expected=0x%" PRIx64, #got, got_, want_); \
} while (0)
/* Returns from the function unless the step passes. */
#define PARENT_TRY(step) do { \
    test_result_t result_ = (step); \
    if (result_ != TEST_PASS) \
        return result_; \
} while (0)

/* Runs a hypercall for a VP, or for the partition when vp is negative. Returns its status. */
uint16_t parent_hypercall(struct tlfs_parent *parent, int vp, uint16_t code, uint16_t reps,
                          const void *input, size_t input_size, void *output,
                          size_t output_size);
/* Writes a register and returns the status. */
uint16_t parent_write(struct tlfs_parent *parent, unsigned vp, uint32_t name, uint64_t value);
uint16_t parent_write_value(struct tlfs_parent *parent, unsigned vp, uint32_t name,
                            union hv_register_value value);
/* Writes a register, which must succeed. */
test_result_t parent_set(struct tlfs_parent *parent, unsigned vp, uint32_t name, uint64_t value);
test_result_t parent_set_value(struct tlfs_parent *parent, unsigned vp, uint32_t name,
                               union hv_register_value value);
test_result_t parent_get_value(struct tlfs_parent *parent, unsigned vp, uint32_t name,
                               union hv_register_value *value);
test_result_t parent_get(struct tlfs_parent *parent, unsigned vp, uint32_t name, uint64_t *value);
/* Reads a register and compares it. */
test_result_t parent_expect(struct tlfs_parent *parent, unsigned vp, uint32_t name,
                            uint64_t expected);
/* Installs an intercept, or removes it when access is zero. Returns the status. */
uint16_t parent_intercept(struct tlfs_parent *parent, enum parent_intercept_type type,
                          uint32_t access, uint64_t parameter);
/* Continues behind the intercepted instruction. */
test_result_t parent_skip(struct tlfs_parent *parent, unsigned vp,
                          const struct parent_message *message);
/*
 * Processor modes for parent_enter(). The code runs at a guest address below 1 MiB. The modes
 * with paging use the tables at cr3.
 */
enum parent_mode {
    MODE_REAL, MODE_V86, MODE_PROTECTED, MODE_PAGING32, MODE_PAE, MODE_COMPATIBILITY, MODE_LONG,
};
struct parent_state {
    union hv_register_value values[16];
};
test_result_t parent_save(struct tlfs_parent *parent, unsigned vp, struct parent_state *state);
test_result_t parent_restore(struct tlfs_parent *parent, unsigned vp,
                             const struct parent_state *state);
test_result_t parent_enter(struct tlfs_parent *parent, unsigned vp, enum parent_mode mode,
                           uint64_t cr3, uint64_t rip);
/* Host address of guest RAM. */
void *parent_memory(struct tlfs_parent *parent, uint64_t gpa);
/* Maps one zeroed page at a GPA without RAM. An existing mapping only changes its access. */
uint8_t *parent_map(struct tlfs_parent *parent, uint64_t gpa, unsigned access);
test_result_t parent_unmap_all(struct tlfs_parent *parent);
uint16_t parent_assert(struct tlfs_parent *parent, uint64_t control, uint64_t destination,
                       uint32_t vector);
/* Translates an address and returns the status. The result holds the code and the flags. */
uint16_t parent_translate(struct tlfs_parent *parent, unsigned vp, uint64_t gva, uint64_t flags,
                          struct hv_output_translate_gva *output);
/* Sends a message of the given type with size payload bytes, or an event flag. */
uint16_t parent_post(struct tlfs_parent *parent, unsigned vp, unsigned sint, uint32_t type,
                     unsigned size);
uint16_t parent_signal(struct tlfs_parent *parent, unsigned vp, unsigned sint, unsigned flag);

#endif
