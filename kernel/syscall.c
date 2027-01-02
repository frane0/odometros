#include "console.h"
#include "imu.h"
#include "mutex.h"
#include "pmp.h"
#include "quad.h"
#include "syscall.h"
#include "task.h"
#include "time.h"
#include "trap.h"

#include <stdint.h>

/**
 * @brief Write a bounded user buffer to the console.
 *
 * Each '\\n' is preceded by '\\r'. The caller must already have checked
 * that the buffer is readable.
 *
 * @param s Buffer to print. Must not be NULL if len is non-zero.
 * @param len Number of bytes to write.
 */
static void syscall_write_buf(const char *s, uint32_t len)
{
    uint32_t i;

    for (i = 0; i < len; i++) {
        if (s[i] == '\n') {
            console_putc('\r');
        }
        console_putc(s[i]);
    }
}

/**
 * @brief Dispatch one syscall from a saved trap frame.
 *
 * Reads the number from a7 and arguments from a0-a2, performs the kernel
 * operation, writes the return value back to frame->a0, and advances mepc
 * past the ecall.
 *
 * @param frame Saved register image of the calling task. Must not be NULL.
 */
void syscall_dispatch(struct trap_frame *frame)
{
    struct tcb *self = task_current();
    uint32_t nr = frame->a7;
    uint32_t ret = 0;

    frame->mepc += 4;

    switch (nr) {
    case SYS_YIELD:
        task_yield_now();
        break;
    case SYS_DELAY:
        time_delay_now(frame->a0);
        break;
    case SYS_EXIT:
        task_exit_now();
        break;
    case SYS_TICKS:
        ret = time_ticks_now();
        break;
    case SYS_WRITE:
        if (self == 0 ||
            !pmp_user_readable(self, frame->a1, frame->a0)) {
            ret = (uint32_t)-1;
            break;
        }
        syscall_write_buf((const char *)frame->a1, frame->a0);
        ret = frame->a0;
        break;
    case SYS_MUTEX_LOCK:
        ret = (uint32_t)mutex_lock_now(frame->a0);
        break;
    case SYS_MUTEX_UNLOCK:
        ret = (uint32_t)mutex_unlock_now(frame->a0);
        break;
    case SYS_QUAD_READ:
        if (self == 0 ||
            !pmp_user_writable(self, frame->a0, sizeof(struct quad_sample))) {
            ret = (uint32_t)-1;
            break;
        }
        quad_hw_read((struct quad_sample *)frame->a0);
        ret = 0;
        break;
    case SYS_IMU_READ:
        if (self == 0 ||
            !pmp_user_writable(self, frame->a0, sizeof(struct imu_sample))) {
            ret = (uint32_t)-1;
            break;
        }
        ret = (uint32_t)imu_hw_read((struct imu_sample *)frame->a0);
        break;
    case SYS_IMU_READ_EULER:
        if (self == 0 ||
            !pmp_user_writable(self, frame->a0, sizeof(struct imu_euler))) {
            ret = (uint32_t)-1;
            break;
        }
        ret = (uint32_t)imu_hw_read_euler((struct imu_euler *)frame->a0);
        break;
    default:
        ret = (uint32_t)-1;
        break;
    }

    frame->a0 = ret;
}
