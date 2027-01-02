// SPDX-License-Identifier: MIT
// Where pages are drawn after the Settings page was open, in the real browser
// shell on a headless LVGL display. No page is loaded from the network.
#include "eBrowser/browser.h"
#include "eBrowser/http.h"
#include "eBrowser/platform.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int s_pass = 0, s_fail = 0, s_cur_fail = 0;
#define TEST(name) static void name(void)
#define RUN(name) do { printf("  %s... ", #name); s_cur_fail = 0; name(); \
    if (s_cur_fail) s_fail++; else { printf("PASS\n"); s_pass++; } } while(0)
#define ASSERT(cond) do { if(!(cond)) { printf("FAIL: %s:%d: %s\n", __FILE__, __LINE__, #cond); s_cur_fail = 1; return; } } while(0)
#define ASSERT_AT(got, want_x, want_y) do { lv_point_t g_ = (got); if (g_.x != (want_x) || g_.y != (want_y)) { \
    printf("FAIL: %s:%d: %s is (%d, %d), expected (%d, %d)\n", __FILE__, __LINE__, #got, \
           (int)g_.x, (int)g_.y, (int)(want_x), (int)(want_y)); s_cur_fail = 1; return; } } while(0)

#define SETTINGS "chrome://settings"
#define HOME     "about:home"
#define OFFLINE  "http://offline.test/"

/* These two stand in for src/network/http.c: there is no connection. */
int eb_http_get(const char *url, eb_http_response_t *resp) {
    (void)url;
    memset(resp, 0, sizeof(*resp));
    return -1;
}

void eb_http_response_free(eb_http_response_t *resp) { (void)resp; }

/* The port layer provides this for the real browser; the test opens nothing. */
bool eb_platform_open_url_in_system_browser(const char *url) {
    (void)url;
    return false;
}

static eb_browser_t b;

/* Top left corner of an object, seen from the top left of the page area. */
static lv_point_t place(lv_obj_t *obj) {
    lv_area_t page, a;
    lv_obj_update_layout(b.root);
    lv_obj_get_coords(b.page_area, &page);
    lv_obj_get_coords(obj, &a);
    lv_point_t p = { a.x1 - page.x1, a.y1 - page.y1 };
    return p;
}

/* What the current page put into the page area first. */
static lv_obj_t *content(void) { return lv_obj_get_child(b.page_area, 0); }

static lv_obj_t *find_label(lv_obj_t *parent, const char *text) {
    for (uint32_t i = 0; i < lv_obj_get_child_count(parent); i++) {
        lv_obj_t *c = lv_obj_get_child(parent, (int32_t)i);
        if (lv_obj_check_type(c, &lv_label_class) && strcmp(lv_label_get_text(c), text) == 0) return c;
        lv_obj_t *deeper = find_label(c, text);
        if (deeper) return deeper;
    }
    return NULL;
}

/* Runs first, before any test has opened the Settings page. */
static lv_point_t s_offline_panel;
TEST(test_places_before_settings) {
    eb_browser_navigate(&b, HOME);
    ASSERT_AT(place(content()), 0, 0);
    eb_browser_navigate(&b, OFFLINE);
    s_offline_panel = place(content());
    ASSERT(s_offline_panel.x > 0 && s_offline_panel.y > 0); /* centred */
}

TEST(test_settings_content_has_a_margin) {
    eb_browser_navigate(&b, SETTINGS);
    lv_obj_t *title = find_label(b.page_area, "Settings");
    ASSERT(title != NULL);
    ASSERT_AT(place(title), 24, 24);
}

TEST(test_page_after_settings_starts_at_the_corner) {
    eb_browser_navigate(&b, SETTINGS);
    eb_browser_navigate(&b, HOME);
    ASSERT_AT(place(content()), 0, 0);
}

TEST(test_builtin_page_after_settings_starts_at_the_corner) {
    eb_browser_navigate(&b, SETTINGS);
    eb_browser_navigate(&b, "chrome://about");
    ASSERT_AT(place(content()), 0, 0);
}

TEST(test_offline_panel_after_settings_is_centred) {
    eb_browser_navigate(&b, SETTINGS);
    eb_browser_navigate(&b, OFFLINE);
    ASSERT_AT(place(content()), s_offline_panel.x, s_offline_panel.y);
}

TEST(test_every_setting_can_be_scrolled_into_view) {
    eb_browser_navigate(&b, SETTINGS);
    lv_obj_t *last = find_label(b.page_area, "Ask where to save each file");
    ASSERT(last != NULL);
    int page_h = lv_obj_get_height(b.page_area);
    ASSERT(place(last).y > page_h);
    lv_obj_scroll_to_view_recursive(last, LV_ANIM_OFF);
    ASSERT(place(last).y >= 0 && place(last).y < page_h);
    eb_browser_navigate(&b, HOME);
    ASSERT_AT(place(content()), 0, 0);
}

static void flush_cb(lv_display_t *disp, const lv_area_t *area, uint8_t *px) {
    (void)area;
    (void)px;
    lv_display_flush_ready(disp);
}

int main(void) {
    static uint8_t draw_buf[800 * 40 * 4];

    setvbuf(stdout, NULL, _IONBF, 0); /* keep the output if a test crashes */
    printf("=== Browser page area tests ===\n");
    lv_init();
    lv_display_t *disp = lv_display_create(800, 600);
    lv_display_set_flush_cb(disp, flush_cb);
    lv_display_set_buffers(disp, draw_buf, NULL, sizeof(draw_buf), LV_DISPLAY_RENDER_MODE_PARTIAL);
    if (!eb_browser_init(&b, lv_screen_active())) {
        printf("FAIL: eb_browser_init\n");
        return EXIT_FAILURE;
    }

    RUN(test_places_before_settings);
    RUN(test_settings_content_has_a_margin);
    RUN(test_page_after_settings_starts_at_the_corner);
    RUN(test_builtin_page_after_settings_starts_at_the_corner);
    RUN(test_offline_panel_after_settings_is_centred);
    RUN(test_every_setting_can_be_scrolled_into_view);

    /* No eb_browser_deinit(): it would save bookmarks to the user's profile. */
    printf("\n%d passed, %d failed\n", s_pass, s_fail);
    return s_fail ? EXIT_FAILURE : EXIT_SUCCESS;
}
