#ifndef HIDEO_OS_BOOT_WARNING_H
#define HIDEO_OS_BOOT_WARNING_H

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    BOOT_ACTION_REBOOT = 0,
    BOOT_ACTION_TRANSFER_DATA = 1
} BootWarningAction;

/* Checks if the startup shortcut was pressed and runs the warning prompt if triggered */
void hideo_check_startup_warning(void);

/* Displays the warning directly and executes the chosen option */
BootWarningAction hideo_show_boot_warning(void);

#ifdef __cplusplus
}
#endif

#endif /* HIDEO_OS_BOOT_WARNING_H */
