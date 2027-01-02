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
#define BROKEN   "http://site.test/line-breaks"
#define ARTICLE  "http://site.test/article"
#define PLAIN    "http://site.test/notes.txt"
#define NOTHING  "http://site.test/no-body"
#define OFFLINE  "http://offline.test/"

typedef struct { const char *url, *type, *body; } page_t;

static const page_t s_pages[] = {
    { TITLED,   "text/html", "<html><head><title>First page</title></head><body><p>One</p></body></html>" },
    { UNTITLED, "text/html", "<html><body><p>Two</p></body></html>" },
    { EMPTY,    "text/html", "<html><head><title></title></head><body><p>Three</p></body></html>" },
    { BLANK,    "text/html", "<html><head><title> \n </title></head><body><p>Four</p></body></html>" },
    { BROKEN,   "text/html", "<html><head><title>\r\n  My\n\t page \n</title></head><body><p>Six</p></body></html>" },
    { ARTICLE,  "text/html", "<html><head><title>An article</title></head><body><article><h1>Heading</h1>"
                             "<p>Five</p></article></body></html>" },
    { PLAIN,    "text/plain", "just text" },
    { NOTHING,  "text/html", "" },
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

/* The title is the second label of the tab's button in the tab strip. */
static lv_obj_t *title_label(void) {
    lv_obj_update_layout(b.tab_bar);
    return lv_obj_get_child(lv_obj_get_child(b.tab_bar, b.active_tab), 1);
}

/* A title that is too wide for the tab is drawn with dots at its end. */
static bool shows(const char *want) {
    const char *text = lv_label_get_text(title_label());
    size_t n = strlen(text);
    if (strcmp(text, want) == 0) return true;
    return n > 3 && strcmp(text + n - 3, "...") == 0 && strncmp(text, want, n - 3) == 0;
}

/* The title is stored, for bookmarks, and drawn on the tab. */
#define ASSERT_TITLE(want) do { ASSERT_STR(title(), want); ASSERT(shows(want)); } while(0)

/* The icon is the first label of the tab's button in the tab strip. */
static const char *icon(void) {
    lv_obj_t *tab = lv_obj_get_child(b.tab_bar, b.active_tab);
    return lv_label_get_text(lv_obj_get_child(tab, 0));
}

TEST(test_title_of_the_page_is_shown) {
    eb_browser_navigate(&b, TITLED);
    ASSERT_TITLE("First page");
}

TEST(test_page_without_a_title_shows_its_address) {
    eb_browser_navigate(&b, TITLED);
    eb_browser_navigate(&b, UNTITLED);
    ASSERT_TITLE(UNTITLED);
}

TEST(test_empty_title_shows_the_address) {
    eb_browser_navigate(&b, TITLED);
    eb_browser_navigate(&b, EMPTY);
    ASSERT_TITLE(EMPTY);
}

TEST(test_blank_title_shows_the_address) {
    eb_browser_navigate(&b, TITLED);
    eb_browser_navigate(&b, BLANK);
    ASSERT_TITLE(BLANK);
}

TEST(test_line_breaks_in_a_title_become_spaces) {
    eb_browser_navigate(&b, BROKEN);
    ASSERT_TITLE("My page");
}

TEST(test_page_that_is_not_html_shows_its_address) {
    eb_browser_navigate(&b, TITLED);
    eb_browser_navigate(&b, PLAIN);
    ASSERT_TITLE(PLAIN);
}

TEST(test_page_that_did_not_load_shows_its_address) {
    eb_browser_navigate(&b, TITLED);
    eb_browser_navigate(&b, OFFLINE);
    ASSERT_TITLE(OFFLINE);
}

TEST(test_page_with_an_empty_body_shows_its_address) {
    eb_browser_navigate(&b, TITLED);
    ASSERT(lv_obj_get_child_count(b.page_area) > 0);
    eb_browser_navigate(&b, NOTHING);
    ASSERT_TITLE(NOTHING);
    ASSERT_STR(icon(), LV_SYMBOL_FILE);
    ASSERT(lv_obj_get_child_count(b.page_area) == 0);
}

TEST(test_first_page_after_the_home_page) {
    eb_browser_home(&b);
    ASSERT_TITLE("New Tab");
    eb_browser_navigate(&b, UNTITLED);
    ASSERT_TITLE(UNTITLED);
}

TEST(test_back_shows_the_title_again) {
    eb_browser_navigate(&b, TITLED);
    eb_browser_navigate(&b, UNTITLED);
    eb_browser_back(&b);
    ASSERT_TITLE("First page");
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
    ASSERT_TITLE("An article");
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

TEST(test_long_address_is_drawn_on_one_line) {
    static const char *const url = OFFLINE "a/long-address/that-does-not-fit/on-a-tab.html";
    eb_browser_navigate(&b, url);
    ASSERT_TITLE(url);
    lv_obj_t *label = title_label();
    ASSERT(strstr(lv_label_get_text(label), "...") != NULL);
    ASSERT(lv_obj_get_height(label) == lv_font_get_line_height(lv_obj_get_style_text_font(label, LV_PART_MAIN)));
}

TEST(test_long_address_is_not_cut_inside_a_character) {
    static const char *const chars[] = { "\xC3\xA9", "\xE2\x82\xAC", "\xF0\x9F\x98\x80" };
    const size_t max = sizeof(b.tabs[0].title) - 1;
    for (size_t c = 0; c < 3; c++) {
        size_t len = strlen(chars[c]);
        for (size_t before = 0; before <= len; before++) { /* bytes of it that fit */
            char url[600];
            memset(url, 'a', sizeof(url) - 1);
            memcpy(url, OFFLINE, strlen(OFFLINE));
            memcpy(url + max - before, chars[c], len);
            url[sizeof(url) - 1] = '\0';
            eb_browser_navigate(&b, url);
            size_t want = before == len ? max : max - before;
            ASSERT(strlen(title()) == want);
            ASSERT(strncmp(title(), url, want) == 0);
        }
    }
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
    RUN(test_line_breaks_in_a_title_become_spaces);
    RUN(test_page_that_is_not_html_shows_its_address);
    RUN(test_page_that_did_not_load_shows_its_address);
    RUN(test_page_with_an_empty_body_shows_its_address);
    RUN(test_first_page_after_the_home_page);
    RUN(test_back_shows_the_title_again);
    RUN(test_bookmark_is_named_after_its_own_page);
    RUN(test_title_is_shown_in_reader_mode);
    RUN(test_loaded_page_has_no_loading_icon);
    RUN(test_long_address_is_cut_to_the_title_size);
    RUN(test_long_address_is_drawn_on_one_line);
    RUN(test_long_address_is_not_cut_inside_a_character);

    /* No eb_browser_deinit(): it would save bookmarks to the user's profile. */
    printf("\n%d passed, %d failed\n", s_pass, s_fail);
    return s_fail ? EXIT_FAILURE : EXIT_SUCCESS;
}
