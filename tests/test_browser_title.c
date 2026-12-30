// SPDX-License-Identifier: MIT
// Tab titles in the real browser shell, on a headless LVGL display. The
// network is replaced by get_page() below, so no server is needed.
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
#define ASSERT_STR(got, want) do { const char *g_ = (got); if (strcmp(g_, (want)) != 0) { \
    printf("FAIL: %s:%d: %s is \"%s\", expected \"%s\"\n", __FILE__, __LINE__, #got, g_, (want)); \
    s_cur_fail = 1; return; } } while(0)

#define TITLED   "http://site.test/titled"
#define UNTITLED "http://site.test/untitled"
#define EMPTY    "http://site.test/empty-title"
#define BLANK    "http://site.test/blank-title"
#define ARTICLE  "http://site.test/article"
#define PLAIN    "http://site.test/notes.txt"
#define OFFLINE  "http://offline.test/"

typedef struct { const char *url, *type, *body; } page_t;

static const page_t s_pages[] = {
    { TITLED,   "text/html", "<html><head><title>First page</title></head><body><p>One</p></body></html>" },
    { UNTITLED, "text/html", "<html><body><p>Two</p></body></html>" },
    { EMPTY,    "text/html", "<html><head><title></title></head><body><p>Three</p></body></html>" },
    { BLANK,    "text/html", "<html><head><title> \n </title></head><body><p>Four</p></body></html>" },
    { ARTICLE,  "text/html", "<html><head><title>An article</title></head><body><article><h1>Heading</h1>"
                             "<p>Five</p></article></body></html>" },
    { PLAIN,    "text/plain", "just text" },
};

static char *copy(const char *s) {
    size_t n = strlen(s) + 1;
    char *p = malloc(n);
    if (p) memcpy(p, s, n);
    return p;
}

/* These two stand in for src/network/http.c. */
int eb_http_get(const char *url, eb_http_response_t *resp) {
    memset(resp, 0, sizeof(*resp));
    for (size_t i = 0; i < sizeof(s_pages) / sizeof(s_pages[0]); i++) {
        if (strcmp(url, s_pages[i].url) != 0) continue;
        resp->status_code = 200;
        resp->content_type = copy(s_pages[i].type);
        resp->body = copy(s_pages[i].body);
        resp->body_len = strlen(s_pages[i].body);
        return 0;
    }
    return -1; /* no connection */
}

void eb_http_response_free(eb_http_response_t *resp) {
    free(resp->body);
    free(resp->content_type);
    free(resp->headers);
    memset(resp, 0, sizeof(*resp));
}

/* The port layer provides this for the real browser; the test opens nothing. */
bool eb_platform_open_url_in_system_browser(const char *url) {
    (void)url;
    return false;
}

static eb_browser_t b;

static const char *title(void) { return b.tabs[b.active_tab].title; }

/* The icon is the first label of the tab's button in the tab strip. */
static const char *icon(void) {
    lv_obj_t *tab = lv_obj_get_child(b.tab_bar, b.active_tab);
    return lv_label_get_text(lv_obj_get_child(tab, 0));
}

TEST(test_title_of_the_page_is_shown) {
    eb_browser_navigate(&b, TITLED);
    ASSERT_STR(title(), "First page");
}

TEST(test_page_without_a_title_shows_its_address) {
    eb_browser_navigate(&b, TITLED);
    eb_browser_navigate(&b, UNTITLED);
    ASSERT_STR(title(), UNTITLED);
}

TEST(test_empty_title_shows_the_address) {
    eb_browser_navigate(&b, TITLED);
    eb_browser_navigate(&b, EMPTY);
    ASSERT_STR(title(), EMPTY);
}

TEST(test_blank_title_shows_the_address) {
    eb_browser_navigate(&b, TITLED);
    eb_browser_navigate(&b, BLANK);
    ASSERT_STR(title(), BLANK);
}

TEST(test_page_that_is_not_html_shows_its_address) {
    eb_browser_navigate(&b, TITLED);
    eb_browser_navigate(&b, PLAIN);
    ASSERT_STR(title(), PLAIN);
}

TEST(test_page_that_did_not_load_shows_its_address) {
    eb_browser_navigate(&b, TITLED);
    eb_browser_navigate(&b, OFFLINE);
    ASSERT_STR(title(), OFFLINE);
}

TEST(test_first_page_after_the_home_page) {
    eb_browser_home(&b);
    ASSERT_STR(title(), "New Tab");
    eb_browser_navigate(&b, UNTITLED);
    ASSERT_STR(title(), UNTITLED);
}

TEST(test_back_shows_the_title_again) {
    eb_browser_navigate(&b, TITLED);
    eb_browser_navigate(&b, UNTITLED);
    eb_browser_back(&b);
    ASSERT_STR(title(), "First page");
}

TEST(test_bookmark_is_named_after_its_own_page) {
    eb_browser_navigate(&b, TITLED);
    eb_browser_navigate(&b, UNTITLED);
    eb_browser_toggle_bookmark_current(&b);
    const eb_bookmark_t *bm = &b.bookmarks.items[b.bookmarks.count - 1];
    ASSERT_STR(bm->url, UNTITLED);
    ASSERT_STR(bm->title, UNTITLED);
}

TEST(test_title_is_shown_in_reader_mode) {
    eb_browser_navigate(&b, TITLED);
    b.reader_mode_active = true;
    eb_browser_navigate(&b, ARTICLE);
    b.reader_mode_active = false;
    ASSERT_STR(title(), "An article");
}

TEST(test_loaded_page_has_no_loading_icon) {
    eb_browser_navigate(&b, TITLED);
    ASSERT_STR(icon(), LV_SYMBOL_FILE);
    eb_browser_navigate(&b, OFFLINE);
    ASSERT_STR(icon(), LV_SYMBOL_FILE);
}

TEST(test_long_address_is_cut_to_the_title_size) {
    char url[600];
    memset(url, 'a', sizeof(url) - 1);
    memcpy(url, OFFLINE, strlen(OFFLINE));
    url[sizeof(url) - 1] = '\0';
    const eb_tab_t *tab = &b.tabs[b.active_tab];
    eb_browser_navigate(&b, url);
    ASSERT(strlen(tab->title) == sizeof(tab->title) - 1);
    ASSERT(strncmp(tab->title, url, sizeof(tab->title) - 1) == 0);
}

static void flush_cb(lv_display_t *disp, const lv_area_t *area, uint8_t *px) {
    (void)area;
    (void)px;
    lv_display_flush_ready(disp);
}

int main(void) {
    static uint8_t draw_buf[800 * 40 * 4];

    setvbuf(stdout, NULL, _IONBF, 0); /* keep the output if a test crashes */
    printf("=== Browser tab title tests ===\n");
    lv_init();
    lv_display_t *disp = lv_display_create(800, 600);
    lv_display_set_flush_cb(disp, flush_cb);
    lv_display_set_buffers(disp, draw_buf, NULL, sizeof(draw_buf), LV_DISPLAY_RENDER_MODE_PARTIAL);
    if (!eb_browser_init(&b, lv_screen_active())) {
        printf("FAIL: eb_browser_init\n");
        return EXIT_FAILURE;
    }
    /* A bookmark list that was loaded with errors is never written to disk, so
     * the bookmark test leaves no file behind, whatever HOME is. */
    b.bookmarks.load_errors = 1;

    RUN(test_title_of_the_page_is_shown);
    RUN(test_page_without_a_title_shows_its_address);
    RUN(test_empty_title_shows_the_address);
    RUN(test_blank_title_shows_the_address);
    RUN(test_page_that_is_not_html_shows_its_address);
    RUN(test_page_that_did_not_load_shows_its_address);
    RUN(test_first_page_after_the_home_page);
    RUN(test_back_shows_the_title_again);
    RUN(test_bookmark_is_named_after_its_own_page);
    RUN(test_title_is_shown_in_reader_mode);
    RUN(test_loaded_page_has_no_loading_icon);
    RUN(test_long_address_is_cut_to_the_title_size);

    /* No eb_browser_deinit(): it would save bookmarks to the user's profile. */
    printf("\n%d passed, %d failed\n", s_pass, s_fail);
    return s_fail ? EXIT_FAILURE : EXIT_SUCCESS;
}
