// SPDX-License-Identifier: MIT
// Flex container layout tests for eBrowser
#include "eBrowser/layout.h"
#include "eBrowser/html_parser.h"
#include <stdio.h>
#include <string.h>

static int s_pass = 0, s_fail = 0;
#define TEST(name) static void name(void)
#define RUN(name) do { int f0 = s_fail; printf("  %s... ", #name); name(); if (s_fail == f0) { printf("PASS\n"); s_pass++; } } while(0)
#define ASSERT(cond) do { if(!(cond)) { printf("FAIL: %s:%d: %s\n", __FILE__, __LINE__, #cond); s_fail++; return; } } while(0)

/* The nth element box with this tag, in document order. */
static eb_layout_box_t *nth_box(eb_layout_context_t *ctx, const char *tag, int nth) {
    for (int i = 0; i < ctx->box_count; i++) {
        eb_layout_box_t *b = &ctx->boxes[i];
        if (b->node && b->node->type == EB_NODE_ELEMENT && strcmp(b->node->tag, tag) == 0 && nth-- == 0)
            return b;
    }
    return NULL;
}

TEST(test_flex_align_items) {
    const char *html = "<div style=\"display:flex;align-items:center\"><i style=\"width:100px;height:100px\"></i><i style=\"width:100px;height:40px\"><b>x</b></i></div>";
    eb_dom_node_t *doc = eb_html_parse(html, strlen(html));
    ASSERT(doc != NULL);
    static eb_layout_context_t ctx;
    static eb_stylesheet_t ss;
    eb_layout_init(&ctx, 800, 480);
    eb_css_init_stylesheet(&ss);
    eb_layout_box_t *root = eb_layout_build(&ctx, doc, &ss);
    ASSERT(root != NULL);
    eb_layout_compute(&ctx, root);
    eb_layout_box_t *box = root->children[0];
    ASSERT(box->child_count == 2);

    eb_layout_box_t *tall = box->children[0], *low = box->children[1];
    ASSERT(low->y - tall->y == 30);
    ASSERT(low->children[0]->y == low->y);
    ASSERT(box->height == 100);
    box->style.align_items = EB_ALIGN_FLEX_END;
    eb_layout_compute(&ctx, root);
    ASSERT(low->y - tall->y == 60);
    box->style.align_items = EB_ALIGN_CENTER;
    box->style.height = 200; box->style.height_auto = false;
    eb_layout_compute(&ctx, root);
    ASSERT(tall->y - box->y == 50);
    ASSERT(low->y - box->y == 80);
    eb_dom_destroy(doc);
}

/* A column flex container puts `gap` between its items, not after the last
 * one, so it is as tall as its items plus (items - 1) gaps. */
TEST(test_flex_column_gap_only_between_items) {
    const int gaps[] = { 0, 1, 8, 10, 25 };
    const char *dirs[] = { "column", "column-reverse" };
    for (unsigned d = 0; d < 2; d++) {
        for (unsigned k = 0; k < sizeof(gaps) / sizeof(gaps[0]); k++) {
            for (int n = 1; n <= 4; n++) {
                char html[1024];
                int len = snprintf(html, sizeof(html),
                    "<section style=\"display:flex;flex-direction:%s;gap:%dpx\">", dirs[d], gaps[k]);
                int items_h = 0;
                for (int i = 0; i < n; i++) {
                    int h = 20 + 5 * i;
                    items_h += h;
                    len += snprintf(html + len, sizeof(html) - (size_t)len,
                                    "<div style=\"height:%dpx\"></div>", h);
                }
                snprintf(html + len, sizeof(html) - (size_t)len, "</section>");

                eb_dom_node_t *dom = eb_html_parse(html, strlen(html));
                ASSERT(dom != NULL);
                eb_stylesheet_t ss;
                eb_css_init_stylesheet(&ss);
                eb_layout_context_t ctx;
                eb_layout_init(&ctx, 800, 480);
                eb_layout_box_t *root = eb_layout_build(&ctx, dom, &ss);
                ASSERT(root != NULL);
                eb_layout_compute(&ctx, root);

                eb_layout_box_t *flex = nth_box(&ctx, "section", 0);
                ASSERT(flex != NULL);
                ASSERT(flex->style.display == EB_DISPLAY_FLEX);
                ASSERT(flex->style.gap == gaps[k]);
                if (flex->height != items_h + (n - 1) * gaps[k])
                    printf("[%s gap=%d items=%d: height %d, want %d] ", dirs[d], gaps[k], n,
                           flex->height, items_h + (n - 1) * gaps[k]);
                ASSERT(flex->height == items_h + (n - 1) * gaps[k]);

                /* Each item starts one gap below the previous one. */
                for (int i = 1; i < n; i++) {
                    eb_layout_box_t *prev = nth_box(&ctx, "div", i - 1);
                    eb_layout_box_t *cur = nth_box(&ctx, "div", i);
                    ASSERT(prev && cur);
                    ASSERT(cur->y == prev->y + prev->height + gaps[k]);
                }
                /* The last item ends at the container's bottom edge. */
                eb_layout_box_t *last = nth_box(&ctx, "div", n - 1);
                ASSERT(last != NULL);
                ASSERT(last->y + last->height == flex->y + flex->height);
                eb_dom_destroy(dom);
            }
        }
    }
}

/* The block after a column flex container starts right below its last item. */
TEST(test_flex_column_gap_next_sibling_position) {
    const char *html =
        "<body><section style=\"display:flex;flex-direction:column;gap:12px\">"
        "<div style=\"height:20px\"></div><div style=\"height:30px\"></div>"
        "</section><p style=\"height:10px\">after</p></body>";
    eb_dom_node_t *dom = eb_html_parse(html, strlen(html));
    ASSERT(dom != NULL);
    eb_stylesheet_t ss;
    eb_css_init_stylesheet(&ss);
    eb_layout_context_t ctx;
    eb_layout_init(&ctx, 800, 480);
    eb_layout_box_t *root = eb_layout_build(&ctx, dom, &ss);
    ASSERT(root != NULL);
    eb_layout_compute(&ctx, root);
    eb_layout_box_t *flex = nth_box(&ctx, "section", 0);
    eb_layout_box_t *p = nth_box(&ctx, "p", 0);
    ASSERT(flex && p);
    if (flex->height != 20 + 12 + 30) printf("[height %d, want %d] ", flex->height, 20 + 12 + 30);
    ASSERT(flex->height == 20 + 12 + 30);
    ASSERT(p->y == flex->y + flex->height + flex->style.margin.bottom + p->style.margin.top);
    eb_dom_destroy(dom);
}

/* Row containers are unchanged: still as tall as the tallest item. */
TEST(test_flex_row_height_unchanged) {
    const char *html =
        "<section style=\"display:flex;gap:10px\">"
        "<div style=\"width:50px;height:20px\"></div><div style=\"width:50px;height:30px\"></div>"
        "</section>";
    eb_dom_node_t *dom = eb_html_parse(html, strlen(html));
    ASSERT(dom != NULL);
    eb_stylesheet_t ss;
    eb_css_init_stylesheet(&ss);
    eb_layout_context_t ctx;
    eb_layout_init(&ctx, 800, 480);
    eb_layout_box_t *root = eb_layout_build(&ctx, dom, &ss);
    ASSERT(root != NULL);
    eb_layout_compute(&ctx, root);
    eb_layout_box_t *flex = nth_box(&ctx, "section", 0);
    eb_layout_box_t *a = nth_box(&ctx, "div", 0);
    eb_layout_box_t *b = nth_box(&ctx, "div", 1);
    ASSERT(flex && a && b);
    ASSERT(flex->height == 30);
    ASSERT(b->x == a->x + a->width + 10);
    eb_dom_destroy(dom);
}

int main(void) {
    printf("=== Flex Layout Tests ===\n");
    RUN(test_flex_column_gap_only_between_items);
    RUN(test_flex_column_gap_next_sibling_position);
    RUN(test_flex_row_height_unchanged);
    RUN(test_flex_align_items);
    printf("\nResults: %d passed, %d failed\n", s_pass, s_fail);
    return s_fail > 0 ? 1 : 0;
}
