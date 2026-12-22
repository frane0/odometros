#include "config.h"
#include "console.h"

void kmain(void)
{
    console_init();
    console_putc('A');
    console_putc('\n');
    console_puts(CONFIG_BANNER);
    console_puts("\n");

    for (;;) {
    }
}
