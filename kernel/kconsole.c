#include "kconsole.h"

/**
 * @brief Initialize the kernel console lock.
 *
 * Console writes now run inside the syscall handler with interrupts
 * disabled on trap entry, so no extra lock is required. The public
 * kconsole print helpers live in lib/ulib/ulib.c and issue SYS_WRITE.
 */
void kconsole_init(void)
{
}
