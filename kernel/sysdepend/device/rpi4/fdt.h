#ifndef FDT_H
#define FDT_H

#include <stdint.h>

/* M6 phase 2: parse DTB passed in x0 at boot. Stub returns 0 until wired. */
int fdt_init_from_boot(void *dtb);

#endif /* FDT_H */
