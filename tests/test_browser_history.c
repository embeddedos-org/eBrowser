// SPDX-License-Identifier: MIT
// Back, forward and reload in the real browser shell, on a headless LVGL
// display. Only built-in pages are loaded, so no network is needed.
#include "eBrowser/browser.h"
#include "eBrowser/platform.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int s_pass = 0, s_fail = 0, s_cur_fail = 0;
#define TEST(name) static void name(void)
#define RUN(name) do { printf("  %s... ", #name); s_cur_fail = 0; name(); \
    if (s_cur_fail) s_fail++; else { printf("PASS\n"); s_pass++; } } while(0)
#define ASSERT(cond) do { if(!(cond)) { printf("FAIL: %s:%d: %s\n", __FILE__, __LINE__, #cond); s_cur_fail = 1; return; } } while(0)

#define PAGE_A "chrome://version"
#define PAGE_B "chrome://about"
#define PAGE_C "chrome://bookmarks"
#define PAGE_D "chrome://downloads"

/* The port layer provides this for the real browser; the test opens nothing. */
bool eb_platform_open_url_in_system_browser(const char *url) {
    (void)url;
    return false;
}

static eb_browser_t b;

static const char *shown(void) { return b.tabs[b.active_tab].url; }

/* Start every test from one tab and the history A, B, C with C shown. */
static void open_abc(void) {
    b.history_count = 0;
    b.history_pos = 0;
    eb_browser_navigate(&b, PAGE_A);
    eb_browser_navigate(&b, PAGE_B);
    eb_browser_navigate(&b, PAGE_C);
}

TEST(test_back_twice_reaches_the_first_page) {
    open_abc();
    eb_browser_back(&b);
    ASSERT(strcmp(shown(), PAGE_B) == 0);
    eb_browser_back(&b);
    ASSERT(strcmp(shown(), PAGE_A) == 0);
    eb_browser_back(&b);
    ASSERT(strcmp(shown(), PAGE_A) == 0);
}

TEST(test_forward_returns_after_back) {
    open_abc();
    eb_browser_back(&b);
    eb_browser_back(&b);
    eb_browser_forward(&b);
    ASSERT(strcmp(shown(), PAGE_B) == 0);
    eb_browser_forward(&b);
    ASSERT(strcmp(shown(), PAGE_C) == 0);
    eb_browser_forward(&b);
    ASSERT(strcmp(shown(), PAGE_C) == 0);
}

TEST(test_back_and_forward_keep_the_list) {
    open_abc();
    eb_browser_back(&b);
    eb_browser_back(&b);
    eb_browser_forward(&b);
    ASSERT(b.history_count == 3);
    ASSERT(strcmp(b.history[0], PAGE_A) == 0);
    ASSERT(strcmp(b.history[1], PAGE_B) == 0);
    ASSERT(strcmp(b.history[2], PAGE_C) == 0);
}

TEST(test_reload_adds_no_entry) {
    open_abc();
    eb_browser_reload(&b);
    eb_browser_reload(&b);
    ASSERT(strcmp(shown(), PAGE_C) == 0);
    ASSERT(b.history_count == 3);
    eb_browser_back(&b);
    ASSERT(strcmp(shown(), PAGE_B) == 0);
}

TEST(test_reload_after_back_keeps_forward) {
    open_abc();
    eb_browser_back(&b);
    eb_browser_reload(&b);
    eb_browser_forward(&b);
    ASSERT(strcmp(shown(), PAGE_C) == 0);
}

TEST(test_new_page_after_back_drops_the_forward_pages) {
    open_abc();
    eb_browser_back(&b);
    eb_browser_navigate(&b, PAGE_D);
    ASSERT(b.history_count == 3);
    ASSERT(strcmp(b.history[1], PAGE_B) == 0);
    ASSERT(strcmp(b.history[2], PAGE_D) == 0);
    eb_browser_forward(&b);
    ASSERT(strcmp(shown(), PAGE_D) == 0);
    eb_browser_back(&b);
    ASSERT(strcmp(shown(), PAGE_B) == 0);
}

TEST(test_switching_tabs_shows_the_other_tab) {
    open_abc();
    ASSERT(eb_browser_new_tab(&b) == 1);
    eb_browser_navigate(&b, PAGE_D);
    eb_browser_next_tab(&b);
    ASSERT(b.active_tab == 0);
    ASSERT(strcmp(shown(), PAGE_C) == 0);
    eb_browser_prev_tab(&b);
    ASSERT(b.active_tab == 1);
    ASSERT(strcmp(shown(), PAGE_D) == 0);
}

static void flush_cb(lv_display_t *disp, const lv_area_t *area, uint8_t *px) {
    (void)area;
    (void)px;
    lv_display_flush_ready(disp);
}

int main(void) {
    static uint8_t draw_buf[800 * 40 * 4];

    setvbuf(stdout, NULL, _IONBF, 0); /* keep the output if a test crashes */
    printf("=== Browser history tests ===\n");
    lv_init();
    lv_display_t *disp = lv_display_create(800, 600);
    lv_display_set_flush_cb(disp, flush_cb);
    lv_display_set_buffers(disp, draw_buf, NULL, sizeof(draw_buf), LV_DISPLAY_RENDER_MODE_PARTIAL);
    if (!eb_browser_init(&b, lv_screen_active())) {
        printf("FAIL: eb_browser_init\n");
        return EXIT_FAILURE;
    }

    RUN(test_back_twice_reaches_the_first_page);
    RUN(test_forward_returns_after_back);
    RUN(test_back_and_forward_keep_the_list);
    RUN(test_reload_adds_no_entry);
    RUN(test_reload_after_back_keeps_forward);
    RUN(test_new_page_after_back_drops_the_forward_pages);
    RUN(test_switching_tabs_shows_the_other_tab);

    /* No eb_browser_deinit(): it would save bookmarks to the user's profile. */
    printf("\n%d passed, %d failed\n", s_pass, s_fail);
    return s_fail ? EXIT_FAILURE : EXIT_SUCCESS;
}
