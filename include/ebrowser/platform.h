// SPDX-License-Identifier: MIT
#ifndef eBrowser_PLATFORM_H
#define eBrowser_PLATFORM_H

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

typedef enum {
    EB_PLATFORM_LINUX,
    EB_PLATFORM_RTOS,
    EB_PLATFORM_BAREMETAL,
    EB_PLATFORM_WINDOWS,
    EB_PLATFORM_WEB,
    EB_PLATFORM_UNKNOWN
} eb_platform_type_t;

eb_platform_type_t eb_platform_detect(void);
const char        *eb_platform_name(void);
uint32_t           eb_platform_tick_ms(void);
void               eb_platform_sleep_ms(uint32_t ms);
void              *eb_platform_alloc(size_t size);
void               eb_platform_free(void *ptr);
size_t             eb_platform_available_memory(void);
bool               eb_platform_file_exists(const char *path);
int                eb_platform_read_file(const char *path, char **out_buf, size_t *out_len);

/* Creates the missing folders on the way to a file. New folders can be opened
 * by the current user only (mode 0700).
 *   path: the file, with '/' between the folders. The file is not created.
 * Returns true if the folder of the file exists now. Returns true without doing
 * anything on Windows, EoS and the web.
 * Example: eb_platform_make_parent_dirs("/home/me/.config/eBrowser/a.json")
 * creates /home/me/.config and /home/me/.config/eBrowser. */
bool               eb_platform_make_parent_dirs(const char *path);

/* Cross-platform "open URL in the user's default system browser".
 * Implementation lives in port/<platform>/platform_open_url.c.
 * Returns true on success. */
bool               eb_platform_open_url_in_system_browser(const char *url);

#endif /* eBrowser_PLATFORM_H */
