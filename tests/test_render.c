// SPDX-License-Identifier: MIT
// The painter fills exactly the pixels of a box: checked on the canvas.
#include "eBrowser/render.h"
#include "eBrowser/html_parser.h"
#include <stdio.h>
#include <string.h>

static int s_pass = 0, s_fail = 0;
#define TEST(name) static void name(void)
#define RUN(name) do { int before = s_fail; printf("  %s... ", #name); name(); \
    if (s_fail == before) { printf("PASS\n"); s_pass++; } } while (0)
#define ASSERT_EQ(got, want) do { int g_ = (got), w_ = (want); if (g_ != w_) { \
    printf("FAIL: %s:%d: %s is %d, expected %d\n", __FILE__, __LINE__, #got, g_, w_); \
    s_fail++; return; } } while (0)

#define CANVAS_W 120
#define CANVAS_H 80

static eb_render_target_t s_rt;

static const eb_color_t WHITE = {255, 255, 255, 255};
static const eb_color_t RED   = {255, 0, 0, 255};
static const eb_color_t BLUE  = {0, 0, 255, 255};

/* The canvas is RGB565 (LV_COLOR_DEPTH 16). The buffer is read directly:
 * lv_canvas_get_px() of LVGL 9.2 reads another column in this format. */
static int is_color(int x, int y, eb_color_t c) {
    lv_draw_buf_t *buf = lv_canvas_get_draw_buf(s_rt.canvas);
    const uint16_t *px = (const uint16_t *)lv_draw_buf_goto_xy(buf, (uint32_t)x, (uint32_t)y);
    return *px == lv_color_to_u16(lv_color_make(c.r, c.g, c.b));
}

static int count_row(int y, eb_color_t c) {
    int n = 0;
    for (int x = 0; x < CANVAS_W; x++) n += is_color(x, y, c);
    return n;
}

static int count_column(int x, eb_color_t c) {
    int n = 0;
    for (int y = 0; y < CANVAS_H; y++) n += is_color(x, y, c);
    return n;
}

static int count_all(eb_color_t c) {
    int n = 0;
    for (int y = 0; y < CANVAS_H; y++) n += count_row(y, c);
    return n;
}

static eb_layout_box_t make_box(int x, int y, int w, int h) {
    eb_layout_box_t box;
    memset(&box, 0, sizeof(box));
    box.x = x; box.y = y; box.width = w; box.height = h;
    return box;
}

static void paint(const eb_layout_box_t *box) {
    eb_render_clear(&s_rt, WHITE);
    eb_render_paint(&s_rt, box);
}

TEST(test_background_fills_the_box) {
    eb_layout_box_t box = make_box(10, 20, 30, 15);
    box.style.background_color = RED;
    paint(&box);
    ASSERT_EQ(count_row(20, RED), 30);
    ASSERT_EQ(count_column(10, RED), 15);
    ASSERT_EQ(is_color(39, 34, RED), 1);
    ASSERT_EQ(is_color(40, 20, WHITE), 1);
    ASSERT_EQ(is_color(10, 35, WHITE), 1);
    ASSERT_EQ(count_all(RED), 30 * 15);
}

TEST(test_border_has_its_width) {
    for (int bw = 1; bw <= 4; bw++) {
        eb_layout_box_t box = make_box(10, 20, 40, 30);
        box.style.border_width = bw;
        box.style.border_color = BLUE;
        paint(&box);
        ASSERT_EQ(count_column(30, BLUE), 2 * bw);     /* top and bottom */
        ASSERT_EQ(count_row(35, BLUE), 2 * bw);        /* left and right */
        ASSERT_EQ(count_all(BLUE), 40 * 30 - (40 - 2 * bw) * (30 - 2 * bw));
        ASSERT_EQ(is_color(49, 49, BLUE), 1);
        ASSERT_EQ(is_color(50, 49, WHITE), 1);
        ASSERT_EQ(is_color(49, 50, WHITE), 1);
    }
}

TEST(test_neighbour_keeps_its_first_column) {
    /* The left box is painted last and must stay out of the right one. */
    eb_layout_box_t parent = make_box(0, 0, 0, 0);
    eb_layout_box_t right = make_box(30, 10, 20, 10);
    eb_layout_box_t left = make_box(10, 10, 20, 10);
    right.style.background_color = BLUE;
    left.style.background_color = RED;
    parent.children[0] = &right;
    parent.children[1] = &left;
    parent.child_count = 2;
    paint(&parent);
    ASSERT_EQ(count_row(15, RED), 20);
    ASSERT_EQ(count_row(15, BLUE), 20);
}

TEST(test_empty_box_paints_nothing) {
    eb_layout_box_t box = make_box(10, 20, 0, 0);
    box.style.background_color = RED;
    paint(&box);
    ASSERT_EQ(count_all(WHITE), CANVAS_W * CANVAS_H);
}

TEST(test_page_with_a_bordered_box) {
    static eb_layout_context_t ctx;
    eb_stylesheet_t ss;
    const char *html = "<html><body><div></div></body></html>";
    const char *css = "body { margin: 0; padding: 0; }"
                      "div { margin: 10px; width: 50px; height: 20px;"
                      " border-width: 1px; border-color: #0000ff; }";
    eb_dom_node_t *dom = eb_html_parse(html, strlen(html));
    eb_css_init_stylesheet(&ss);
    eb_css_parse(&ss, css, strlen(css));
    eb_layout_init(&ctx, CANVAS_W, CANVAS_H);
    eb_layout_box_t *root = eb_layout_build(&ctx, eb_dom_find_by_tag(dom, "body"), &ss);
    eb_layout_compute(&ctx, root);
    const eb_layout_box_t *div = root->children[0];
    int middle = div->x + div->width / 2;
    paint(root);
    eb_dom_destroy(dom);
    ASSERT_EQ(count_column(middle, BLUE), 2);
}

int main(void) {
    printf("=== Render Tests ===\n");
    lv_init();
    lv_display_create(CANVAS_W, CANVAS_H);
    eb_render_init(&s_rt, lv_screen_active(), CANVAS_W, CANVAS_H);
    const lv_draw_buf_t *buf = lv_canvas_get_draw_buf(s_rt.canvas);
    if (buf->header.cf != LV_COLOR_FORMAT_RGB565) {
        printf("FAIL: the canvas is not RGB565, the pixel checks do not apply\n");
        return 1;
    }
    RUN(test_background_fills_the_box);
    RUN(test_border_has_its_width);
    RUN(test_neighbour_keeps_its_first_column);
    RUN(test_empty_box_paints_nothing);
    RUN(test_page_with_a_bordered_box);
    eb_render_deinit(&s_rt);
    lv_deinit();
    printf("\nResults: %d passed, %d failed\n", s_pass, s_fail);
    return s_fail ? 1 : 0;
}
