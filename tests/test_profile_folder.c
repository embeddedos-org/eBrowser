// SPDX-License-Identifier: MIT
// The first start of the browser for a user who has no profile folder yet.
// Drives the browser shell on a headless LVGL display.
#include "eBrowser/browser.h"
#include "eBrowser/platform.h"
#include "eBrowser/settings_page.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

static int s_pass = 0, s_fail = 0, s_cur_fail = 0;
#define TEST(name) static void name(void)
#define RUN(name) do { printf("  %s... ", #name); s_cur_fail = 0; name(); \
    if (s_cur_fail) s_fail++; else { printf("PASS\n"); s_pass++; } } while(0)
#define ASSERT(cond) do { if(!(cond)) { printf("FAIL: %s:%d: %s\n", __FILE__, __LINE__, #cond); s_cur_fail = 1; return; } } while(0)

#define CONFIG    PROFILE_HOME "/.config"
#define PROFILE   CONFIG "/eBrowser"
#define BOOKMARKS PROFILE "/bookmarks.json"
#define SETTINGS  PROFILE "/settings.kv"

/* The port layer provides this for the real browser; the test opens nothing. */
bool eb_platform_open_url_in_system_browser(const char *url) {
    (void)url;
    return false;
}

static eb_browser_t b;

static void flush_cb(lv_display_t *disp, const lv_area_t *area, uint8_t *px_map) {
    (void)area;
    (void)px_map;
    lv_display_flush_ready(disp);
}

static void remove_profile(void) {
    remove(BOOKMARKS);
    remove(BOOKMARKS ".bak");
    remove(SETTINGS);
    rmdir(PROFILE);
    rmdir(CONFIG);
}

TEST(test_a_bookmark_is_saved) {
    eb_browser_navigate(&b, "chrome://version");
    eb_browser_toggle_bookmark_current(&b);
    char *text = NULL;
    size_t len = 0;
    ASSERT(eb_platform_read_file(BOOKMARKS, &text, &len) == 0);
    bool found = strstr(text, "chrome://version") != NULL;
    free(text);
    ASSERT(found);
}

TEST(test_a_setting_is_saved) {
    char value[64];
    ASSERT(eb_settings_set_string("startup.url", "https://example.com"));
    eb_settings_deinit();
    ASSERT(eb_settings_init());
    ASSERT(eb_settings_get_string("startup.url", value, sizeof(value)));
    ASSERT(strcmp(value, "https://example.com") == 0);
}

TEST(test_only_the_user_can_open_the_folder) {
    struct stat st;
    ASSERT(stat(PROFILE, &st) == 0);
    ASSERT(S_ISDIR(st.st_mode));
    ASSERT((st.st_mode & 0777) == 0700);
}

TEST(test_make_parent_dirs_reports_the_result) {
    ASSERT(eb_platform_make_parent_dirs(PROFILE "/a/b/file"));
    ASSERT(eb_platform_file_exists(PROFILE "/a/b"));
    rmdir(PROFILE "/a/b");
    rmdir(PROFILE "/a");
    /* A file is in the way of the folder. */
    ASSERT(!eb_platform_make_parent_dirs(BOOKMARKS "/file"));
}

int main(void) {
    static uint8_t draw_buf[800 * 40 * 4];

    setvbuf(stdout, NULL, _IONBF, 0); /* keep the output if a test crashes */
    printf("=== Profile folder tests ===\n");
    /* Keep the test away from the user's own profile, also without CTest. */
    setenv("HOME", PROFILE_HOME, 1);
    remove_profile();
    if (eb_platform_file_exists(CONFIG)) {
        printf("FAIL: cannot remove %s\n", CONFIG);
        return EXIT_FAILURE;
    }

    lv_init();
    lv_display_t *disp = lv_display_create(800, 600);
    lv_display_set_flush_cb(disp, flush_cb);
    lv_display_set_buffers(disp, draw_buf, NULL, sizeof(draw_buf), LV_DISPLAY_RENDER_MODE_PARTIAL);
    if (!eb_browser_init(&b, lv_screen_active())) {
        printf("FAIL: eb_browser_init\n");
        return EXIT_FAILURE;
    }

    RUN(test_a_bookmark_is_saved);
    RUN(test_a_setting_is_saved);
    RUN(test_only_the_user_can_open_the_folder);
    RUN(test_make_parent_dirs_reports_the_result);

    printf("\n%d passed, %d failed\n", s_pass, s_fail);
    return s_fail ? EXIT_FAILURE : EXIT_SUCCESS;
}
