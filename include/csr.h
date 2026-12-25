#ifndef ODOMETROS_CSR_H
#define ODOMETROS_CSR_H

#include <stdint.h>

#define MSTATUS_MIE     (1u << 3)
#define MSTATUS_MPIE    (1u << 7)
#define MSTATUS_MPP     (3u << 11)

#define MIE_MSIE        (1u << 3)
#define MIE_MTIE        (1u << 7)
#define MIE_MEIE        (1u << 11)

#define MCAUSE_INT      (1u << 31)
#define IRQ_MSI         3u
#define IRQ_MTI         7u
#define IRQ_MEI         11u

#define EXC_ILLEGAL     2u
#define EXC_ECALL_M     11u

static inline uint32_t csr_read_mstatus(void)
{
    uint32_t v;
    __asm__ volatile ("csrr %0, mstatus" : "=r"(v));
    return v;
}

static inline void csr_write_mstatus(uint32_t v)
{
    __asm__ volatile ("csrw mstatus, %0" :: "r"(v));
}

static inline void csr_set_mstatus(uint32_t mask)
{
    __asm__ volatile ("csrs mstatus, %0" :: "r"(mask));
}

static inline void csr_clear_mstatus(uint32_t mask)
{
    __asm__ volatile ("csrc mstatus, %0" :: "r"(mask));
}

static inline uint32_t csr_read_mie(void)
{
    uint32_t v;
    __asm__ volatile ("csrr %0, mie" : "=r"(v));
    return v;
}

static inline void csr_set_mie(uint32_t mask)
{
    __asm__ volatile ("csrs mie, %0" :: "r"(mask));
}

static inline void csr_write_mtvec(uint32_t v)
{
    __asm__ volatile ("csrw mtvec, %0" :: "r"(v));
}

static inline uint32_t csr_read_mcause(void)
{
    uint32_t v;
    __asm__ volatile ("csrr %0, mcause" : "=r"(v));
    return v;
}

static inline uint32_t csr_read_mepc(void)
{
    uint32_t v;
    __asm__ volatile ("csrr %0, mepc" : "=r"(v));
    return v;
}

static inline void csr_write_mepc(uint32_t v)
{
    __asm__ volatile ("csrw mepc, %0" :: "r"(v));
}

static inline uint32_t csr_read_mtval(void)
{
    uint32_t v;
    __asm__ volatile ("csrr %0, mtval" : "=r"(v));
    return v;
}

#endif
