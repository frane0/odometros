#include "console.h"
#include "kconsole.h"
#include "mutex.h"

static struct mutex console_lock;

/**
 * @brief Initialize the kernel console lock.
 *
 * Must be called after mutex support is available and before any task
 * prints through the kconsole helpers.
 */
void kconsole_init(void)
{
    mutex_init(&console_lock);
}

/**
 * @brief Write a NUL-terminated string while holding the console lock.
 *
 * @param s String to print. Must not be NULL.
 */
void kconsole_puts(const char *s)
{
    mutex_lock(&console_lock);
    console_puts(s);
    mutex_unlock(&console_lock);
}

/**
 * @brief Print an unsigned 32-bit decimal value under the console lock.
 *
 * @param value Number to print.
 */
void kconsole_put_u32(uint32_t value)
{
    mutex_lock(&console_lock);
    console_put_u32(value);
    mutex_unlock(&console_lock);
}

/**
 * @brief Write one character while holding the console lock.
 *
 * @param c Character to send.
 */
void kconsole_putc(char c)
{
    mutex_lock(&console_lock);
    console_putc(c);
    mutex_unlock(&console_lock);
}
