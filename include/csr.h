#ifndef ODOMETROS_CSR_H
#define ODOMETROS_CSR_H

#include <stdint.h>

#define MSTATUS_MIE     (1u << 3)
#define MSTATUS_MPIE    (1u << 7)
#define MSTATUS_MPP     (3u << 11)
#define MSTATUS_MPP_U   (0u << 11)
#define MSTATUS_MPP_M   (3u << 11)

#define MIE_MSIE        (1u << 3)
#define MIE_MTIE        (1u << 7)
#define MIE_MEIE        (1u << 11)

#define MCAUSE_INT      (1u << 31)
#define IRQ_MSI         3u
#define IRQ_MTI         7u
#define IRQ_MEI         11u

#define EXC_INSN_MISALIGN 0u
#define EXC_INSN_ACCESS   1u
#define EXC_ILLEGAL       2u
#define EXC_BREAKPOINT    3u
#define EXC_LOAD_MISALIGN 4u
#define EXC_LOAD_ACCESS   5u
#define EXC_STORE_MISALIGN 6u
#define EXC_STORE_ACCESS  7u
#define EXC_ECALL_U       8u
#define EXC_ECALL_M       11u

/**
 * @brief Read the machine status register.
 *
 * Must be called from machine mode.
 *
 * @return Current mstatus value.
 */
static inline uint32_t csr_read_mstatus(void)
{
    uint32_t v;
    __asm__ volatile ("csrr %0, mstatus" : "=r"(v));
    return v;
}

/**
 * @brief Write the machine status register.
 *
 * Must be called from machine mode.
 *
 * @param v Value written to mstatus.
 */
static inline void csr_write_mstatus(uint32_t v)
{
    __asm__ volatile ("csrw mstatus, %0" :: "r"(v));
}

/**
 * @brief Set bits in the machine status register.
 *
 * @param mask Bits to set in mstatus. Other bits are left unchanged.
 */
static inline void csr_set_mstatus(uint32_t mask)
{
    __asm__ volatile ("csrs mstatus, %0" :: "r"(mask));
}

/**
 * @brief Clear bits in the machine status register.
 *
 * @param mask Bits to clear in mstatus. Other bits are left unchanged.
 */
static inline void csr_clear_mstatus(uint32_t mask)
{
    __asm__ volatile ("csrc mstatus, %0" :: "r"(mask));
}

/**
 * @brief Read the machine interrupt-enable register.
 *
 * @return Current mie value.
 */
static inline uint32_t csr_read_mie(void)
{
    uint32_t v;
    __asm__ volatile ("csrr %0, mie" : "=r"(v));
    return v;
}

/**
 * @brief Set bits in the machine interrupt-enable register.
 *
 * @param mask Bits to set in mie. Other bits are left unchanged.
 */
static inline void csr_set_mie(uint32_t mask)
{
    __asm__ volatile ("csrs mie, %0" :: "r"(mask));
}

/**
 * @brief Write the machine trap-vector base register.
 *
 * The address must be aligned as required by the platform mtvec mode.
 *
 * @param v Trap entry address written to mtvec.
 */
static inline void csr_write_mtvec(uint32_t v)
{
    __asm__ volatile ("csrw mtvec, %0" :: "r"(v));
}

/**
 * @brief Read the machine trap cause register.
 *
 * @return Current mcause value. Bit 31 is set for interrupts.
 */
static inline uint32_t csr_read_mcause(void)
{
    uint32_t v;
    __asm__ volatile ("csrr %0, mcause" : "=r"(v));
    return v;
}

/**
 * @brief Read the machine exception program counter.
 *
 * @return Current mepc value.
 */
static inline uint32_t csr_read_mepc(void)
{
    uint32_t v;
    __asm__ volatile ("csrr %0, mepc" : "=r"(v));
    return v;
}

/**
 * @brief Write the machine exception program counter.
 *
 * @param v Address restored by the next mret.
 */
static inline void csr_write_mepc(uint32_t v)
{
    __asm__ volatile ("csrw mepc, %0" :: "r"(v));
}

/**
 * @brief Write the machine counter-enable register.
 *
 * Bits 2:0 enable U-mode access to cycle, time, and instret.
 *
 * @param v Value written to mcounteren.
 */
static inline void csr_write_mcounteren(uint32_t v)
{
    __asm__ volatile ("csrw mcounteren, %0" :: "r"(v));
}

/**
 * @brief Write the machine scratch register.
 *
 * The trap path keeps the kernel IRQ stack pointer here while a task runs.
 *
 * @param v Value written to mscratch.
 */
static inline void csr_write_mscratch(uint32_t v)
{
    __asm__ volatile ("csrw mscratch, %0" :: "r"(v));
}

/**
 * @brief Read the machine trap value register.
 *
 * @return Current mtval value, typically a faulting address or instruction.
 */
static inline uint32_t csr_read_mtval(void)
{
    uint32_t v;
    __asm__ volatile ("csrr %0, mtval" : "=r"(v));
    return v;
}

#endif
