// SPDX-License-Identifier: MIT
// Comprehensive layout engine tests for eBrowser web browser
#include "eBrowser/layout.h"
#include "eBrowser/html_parser.h"
#include <stdio.h>
#include <string.h>

static int s_pass = 0, s_fail = 0;
#define TEST(name) static void name(void)
#define RUN(name) do { printf("  %s... ", #name); name(); printf("PASS\n"); s_pass++; } while(0)
#define ASSERT(cond) do { if(!(cond)) { printf("FAIL: %s:%d: %s\n", __FILE__, __LINE__, #cond); s_fail++; return; } } while(0)

// --- Context Initialization ---

TEST(test_layout_init_800x480) {
    eb_layout_context_t ctx;
    eb_layout_init(&ctx, 800, 480);
    ASSERT(ctx.viewport_width == 800);
    ASSERT(ctx.viewport_height == 480);
    ASSERT(ctx.box_count == 0);
}

TEST(test_layout_init_320x240) {
    eb_layout_context_t ctx;
    eb_layout_init(&ctx, 320, 240);
    ASSERT(ctx.viewport_width == 320);
    ASSERT(ctx.viewport_height == 240);
}

/* Lays out html in an 800x480 viewport; the caller destroys the returned document. */
static eb_layout_context_t lay_hidden_attribute;
static eb_dom_node_t *lay_out_hidden_attribute(const char *html) {
    eb_stylesheet_t ss;
    eb_css_init_stylesheet(&ss);
    eb_dom_node_t *dom = eb_html_parse(html, strlen(html));
    eb_layout_init(&lay_hidden_attribute, 800, 480);
    eb_layout_box_t *root = dom ? eb_layout_build(&lay_hidden_attribute, dom, &ss) : NULL;
    if (root) eb_layout_compute(&lay_hidden_attribute, root);
    return dom;
}
/* The box of the nth node with this tag, or of the nth text node for "#text". */
static eb_layout_box_t *box_hidden_attribute(const char *tag, int nth) {
    for (int i = 0; i < lay_hidden_attribute.box_count; i++) {
        const eb_dom_node_t *n = lay_hidden_attribute.boxes[i].node;
        bool hit = strcmp(tag, "#text") == 0 ? n->type == EB_NODE_TEXT : n->type == EB_NODE_ELEMENT && strcmp(n->tag, tag) == 0;
        if (hit && nth-- == 0) return &lay_hidden_attribute.boxes[i];
    }
    return NULL;
}

TEST(test_hidden_attribute) {
    eb_dom_node_t *dom = lay_out_hidden_attribute("<div hidden><b>a</b></div><p>b</p>");
    ASSERT(dom != NULL);
    ASSERT(box_hidden_attribute("div", 0) == NULL && box_hidden_attribute("b", 0) == NULL);
    ASSERT(box_hidden_attribute("p", 0) != NULL);
    ASSERT(box_hidden_attribute("#text", 0) && strcmp(box_hidden_attribute("#text", 0)->node->text, "b") == 0);
    eb_dom_destroy(dom);
}

TEST(test_layout_init_1920x1080) {
    eb_layout_context_t ctx;
    eb_layout_init(&ctx, 1920, 1080);
    ASSERT(ctx.viewport_width == 1920);
    ASSERT(ctx.viewport_height == 1080);
}

// --- Tree Building ---

TEST(test_build_simple_paragraph) {
    const char *html = "<html><body><p>Hello World</p></body></html>";
    eb_dom_node_t *dom = eb_html_parse(html, strlen(html));
    ASSERT(dom != NULL);
    eb_stylesheet_t ss;
    eb_css_init_stylesheet(&ss);
    eb_layout_context_t ctx;
    eb_layout_init(&ctx, 800, 480);
    eb_layout_box_t *root = eb_layout_build(&ctx, dom, &ss);
    ASSERT(root != NULL);
    ASSERT(ctx.box_count > 0);
    eb_dom_destroy(dom);
}

TEST(test_build_nested_divs) {
    const char *html = "<div><div><div><p>Deep</p></div></div></div>";
    eb_dom_node_t *dom = eb_html_parse(html, strlen(html));
    eb_stylesheet_t ss;
    eb_css_init_stylesheet(&ss);
    eb_layout_context_t ctx;
    eb_layout_init(&ctx, 800, 480);
    eb_layout_box_t *root = eb_layout_build(&ctx, dom, &ss);
    ASSERT(root != NULL);
    ASSERT(root->child_count > 0);
    eb_dom_destroy(dom);
}

TEST(test_build_display_none_skipped) {
    const char *css = ".hidden { display: none; }";
    const char *html = "<div><div class=\"hidden\">Hidden</div><p>Visible</p></div>";
    eb_dom_node_t *dom = eb_html_parse(html, strlen(html));
    eb_stylesheet_t ss;
    eb_css_init_stylesheet(&ss);
    eb_css_parse(&ss, css, strlen(css));
    eb_layout_context_t ctx;
    eb_layout_init(&ctx, 800, 480);
    eb_layout_box_t *root = eb_layout_build(&ctx, dom, &ss);
    ASSERT(root != NULL);
    eb_dom_destroy(dom);
}

TEST(test_build_null_dom) {
    eb_layout_context_t ctx;
    eb_layout_init(&ctx, 800, 480);
    eb_layout_box_t *root = eb_layout_build(&ctx, NULL, NULL);
    ASSERT(root == NULL);
}

TEST(test_build_null_context) {
    const char *html = "<p>Test</p>";
    eb_dom_node_t *dom = eb_html_parse(html, strlen(html));
    eb_layout_box_t *root = eb_layout_build(NULL, dom, NULL);
    ASSERT(root == NULL);
    eb_dom_destroy(dom);
}

// --- Layout Computation ---

/* Lays out html in an 800x480 viewport; the caller destroys the returned document. */
static eb_layout_context_t lay_utf8_text_width;
static eb_dom_node_t *lay_out_utf8_text_width(const char *html) {
    eb_stylesheet_t ss;
    eb_css_init_stylesheet(&ss);
    eb_dom_node_t *dom = eb_html_parse(html, strlen(html));
    eb_layout_init(&lay_utf8_text_width, 800, 480);
    eb_layout_box_t *root = dom ? eb_layout_build(&lay_utf8_text_width, dom, &ss) : NULL;
    if (root) eb_layout_compute(&lay_utf8_text_width, root);
    return dom;
}
/* The box of the nth node with this tag, or of the nth text node for "#text". */
static eb_layout_box_t *box_utf8_text_width(const char *tag, int nth) {
    for (int i = 0; i < lay_utf8_text_width.box_count; i++) {
        const eb_dom_node_t *n = lay_utf8_text_width.boxes[i].node;
        bool hit = strcmp(tag, "#text") == 0 ? n->type == EB_NODE_TEXT : n->type == EB_NODE_ELEMENT && strcmp(n->tag, tag) == 0;
        if (hit && nth-- == 0) return &lay_utf8_text_width.boxes[i];
    }
    return NULL;
}

TEST(test_text_width_counts_characters) {
    static const struct { const char *text; int width; } cases[] = {
        {"\xC3\xA9\xC3\xA9\xC3\xA9\xC3\xA9", 32}, {"\xE6\x97\xA5\xE6\x9C\xAC", 16}, {"\xF0\x9F\x98\x80" "a", 16}, {"abcd", 32},
    };
    for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
        eb_dom_node_t *dom = lay_out_utf8_text_width(cases[i].text);
        ASSERT(dom != NULL);
        ASSERT(box_utf8_text_width("#text", 0) && box_utf8_text_width("#text", 0)->width == cases[i].width);
        eb_dom_destroy(dom);
    }
}

TEST(test_compute_block_width) {
    const char *html = "<html><body><div><p>Content</p></div></body></html>";
    eb_dom_node_t *dom = eb_html_parse(html, strlen(html));
    eb_stylesheet_t ss;
    eb_css_init_stylesheet(&ss);
    eb_layout_context_t ctx;
    eb_layout_init(&ctx, 800, 480);
    eb_layout_box_t *root = eb_layout_build(&ctx, dom, &ss);
    ASSERT(root != NULL);
    eb_layout_compute(&ctx, root);
    ASSERT(root->width > 0);
    ASSERT(root->width <= 800);
    eb_dom_destroy(dom);
}

TEST(test_compute_block_stacking) {
    const char *html = "<div><p>First</p><p>Second</p><p>Third</p></div>";
    eb_dom_node_t *dom = eb_html_parse(html, strlen(html));
    eb_stylesheet_t ss;
    eb_css_init_stylesheet(&ss);
    eb_layout_context_t ctx;
    eb_layout_init(&ctx, 800, 480);
    eb_layout_box_t *root = eb_layout_build(&ctx, dom, &ss);
    eb_layout_compute(&ctx, root);
    ASSERT(root != NULL);
    ASSERT(root->height > 0);
    eb_dom_destroy(dom);
}

TEST(test_compute_margin_spacing) {
    const char *css = "p { margin: 20px; }";
    const char *html = "<div><p>With margins</p></div>";
    eb_dom_node_t *dom = eb_html_parse(html, strlen(html));
    eb_stylesheet_t ss;
    eb_css_init_stylesheet(&ss);
    eb_css_parse(&ss, css, strlen(css));
    eb_layout_context_t ctx;
    eb_layout_init(&ctx, 800, 480);
    eb_layout_box_t *root = eb_layout_build(&ctx, dom, &ss);
    eb_layout_compute(&ctx, root);
    eb_dom_destroy(dom);
}

TEST(test_compute_padding) {
    const char *css = "div { padding: 10px; }";
    const char *html = "<div><p>Padded</p></div>";
    eb_dom_node_t *dom = eb_html_parse(html, strlen(html));
    eb_stylesheet_t ss;
    eb_css_init_stylesheet(&ss);
    eb_css_parse(&ss, css, strlen(css));
    eb_layout_context_t ctx;
    eb_layout_init(&ctx, 800, 480);
    eb_layout_box_t *root = eb_layout_build(&ctx, dom, &ss);
    eb_layout_compute(&ctx, root);
    eb_dom_destroy(dom);
}

TEST(test_compute_fixed_width) {
    const char *css = "div { width: 400px; }";
    const char *html = "<div>Fixed width</div>";
    eb_dom_node_t *dom = eb_html_parse(html, strlen(html));
    eb_stylesheet_t ss;
    eb_css_init_stylesheet(&ss);
    eb_css_parse(&ss, css, strlen(css));
    eb_layout_context_t ctx;
    eb_layout_init(&ctx, 800, 480);
    eb_layout_box_t *root = eb_layout_build(&ctx, dom, &ss);
    eb_layout_compute(&ctx, root);
    eb_dom_destroy(dom);
}

TEST(test_compute_fixed_height) {
    const char *css = "div { height: 200px; }";
    const char *html = "<div>Fixed height</div>";
    eb_dom_node_t *dom = eb_html_parse(html, strlen(html));
    eb_stylesheet_t ss;
    eb_css_init_stylesheet(&ss);
    eb_css_parse(&ss, css, strlen(css));
    eb_layout_context_t ctx;
    eb_layout_init(&ctx, 800, 480);
    eb_layout_box_t *root = eb_layout_build(&ctx, dom, &ss);
    eb_layout_compute(&ctx, root);
    eb_dom_destroy(dom);
}

/* Lays out html in an 800x480 viewport; the caller destroys the returned document. */
static eb_layout_context_t lay_cell_content;
static eb_dom_node_t *lay_out_cell_content(const char *html) {
    eb_stylesheet_t ss;
    eb_css_init_stylesheet(&ss);
    eb_dom_node_t *dom = eb_html_parse(html, strlen(html));
    eb_layout_init(&lay_cell_content, 800, 480);
    eb_layout_box_t *root = dom ? eb_layout_build(&lay_cell_content, dom, &ss) : NULL;
    if (root) eb_layout_compute(&lay_cell_content, root);
    return dom;
}
/* The box of the nth node with this tag, or of the nth text node for "#text". */
static eb_layout_box_t *box_cell_content(const char *tag, int nth) {
    for (int i = 0; i < lay_cell_content.box_count; i++) {
        const eb_dom_node_t *n = lay_cell_content.boxes[i].node;
        bool hit = strcmp(tag, "#text") == 0 ? n->type == EB_NODE_TEXT : n->type == EB_NODE_ELEMENT && strcmp(n->tag, tag) == 0;
        if (hit && nth-- == 0) return &lay_cell_content.boxes[i];
    }
    return NULL;
}

TEST(test_nested_content_of_a_table_cell) {
    eb_dom_node_t *dom = lay_out_cell_content("<p>x</p><table><tr><td>t</td><td><b>one</b></td></tr></table>");
    ASSERT(dom != NULL);
    eb_layout_box_t *td = box_cell_content("td", 1), *one = box_cell_content("#text", 2), *tr = box_cell_content("tr", 0);
    ASSERT(td && one && tr);
    ASSERT(one->x >= td->x && one->y >= td->y && one->width == 24 && one->height == 20);
    ASSERT(one->y + one->height <= tr->y + tr->height);
    eb_dom_destroy(dom);
}

TEST(test_compute_null) {
    eb_layout_context_t ctx;
    eb_layout_init(&ctx, 800, 480);
    eb_layout_compute(NULL, NULL);
    eb_layout_compute(&ctx, NULL);
}

// --- Real-world Layouts ---

TEST(test_layout_blog_post) {
    const char *html =
        "<html><body>"
        "<header><h1>Blog Title</h1></header>"
        "<article>"
        "<h2>Post Title</h2>"
        "<p>First paragraph of the post with some text.</p>"
        "<p>Second paragraph with <strong>bold</strong> and <em>italic</em> text.</p>"
        "<ul><li>Item 1</li><li>Item 2</li><li>Item 3</li></ul>"
        "</article>"
        "<footer><p>Copyright 2025</p></footer>"
        "</body></html>";
    eb_dom_node_t *dom = eb_html_parse(html, strlen(html));
    eb_stylesheet_t ss;
    eb_css_init_stylesheet(&ss);
    eb_layout_context_t ctx;
    eb_layout_init(&ctx, 800, 480);
    eb_layout_box_t *root = eb_layout_build(&ctx, dom, &ss);
    ASSERT(root != NULL);
    eb_layout_compute(&ctx, root);
    ASSERT(root->width > 0);
    ASSERT(root->height > 0);
    eb_dom_destroy(dom);
}

TEST(test_layout_with_css) {
    const char *css =
        "body { margin: 0; padding: 20px; }"
        "h1 { color: #333; margin-bottom: 10px; }"
        ".container { width: 600px; margin: 0; padding: 10px; }"
        "p { font-size: 14px; margin: 8px; }";
    const char *html =
        "<body><div class=\"container\">"
        "<h1>Styled Page</h1>"
        "<p>This page has CSS styling applied.</p>"
        "</div></body>";
    eb_dom_node_t *dom = eb_html_parse(html, strlen(html));
    eb_stylesheet_t ss;
    eb_css_init_stylesheet(&ss);
    eb_css_parse(&ss, css, strlen(css));
    eb_layout_context_t ctx;
    eb_layout_init(&ctx, 800, 480);
    eb_layout_box_t *root = eb_layout_build(&ctx, dom, &ss);
    ASSERT(root != NULL);
    eb_layout_compute(&ctx, root);
    eb_dom_destroy(dom);
}

TEST(test_layout_small_viewport) {
    const char *html = "<body><div><p>Small screen content</p><p>Another paragraph</p></div></body>";
    eb_dom_node_t *dom = eb_html_parse(html, strlen(html));
    eb_stylesheet_t ss;
    eb_css_init_stylesheet(&ss);
    eb_layout_context_t ctx;
    eb_layout_init(&ctx, 320, 240);
    eb_layout_box_t *root = eb_layout_build(&ctx, dom, &ss);
    ASSERT(root != NULL);
    eb_layout_compute(&ctx, root);
    ASSERT(root->width <= 320);
    eb_dom_destroy(dom);
}

static eb_layout_box_t *find_box(eb_layout_context_t *ctx, const char *tag, int nth) {
    for (int i = 0; i < ctx->box_count; i++) {
        eb_layout_box_t *b = &ctx->boxes[i];
        if (b->node && b->node->type == EB_NODE_ELEMENT && strcmp(b->node->tag, tag) == 0 && nth-- == 0)
            return b;
    }
    return NULL;
}

/* A table cell's padding belongs in its row's height once, not twice. The
 * cell box is laid out as its content box (x/y/width already step inside the
 * padding), so the row is content + padding-top + padding-bottom tall and
 * the cell's content ends padding-bottom above the row's bottom edge. */
TEST(test_table_cell_padding_counted_once) {
    const int pads[] = { 0, 1, 4, 10, 25 };
    for (unsigned k = 0; k < sizeof(pads) / sizeof(pads[0]); k++) {
        char html[256];
        snprintf(html, sizeof(html),
                 "<table><tr><td style=\"padding:%dpx\">Cell</td></tr></table>", pads[k]);
        eb_dom_node_t *dom = eb_html_parse(html, strlen(html));
        ASSERT(dom != NULL);
        eb_stylesheet_t ss;
        eb_css_init_stylesheet(&ss);
        eb_layout_context_t ctx;
        eb_layout_init(&ctx, 800, 480);
        eb_layout_box_t *root = eb_layout_build(&ctx, dom, &ss);
        ASSERT(root != NULL);
        eb_layout_compute(&ctx, root);
        eb_layout_box_t *table = find_box(&ctx, "table", 0);
        eb_layout_box_t *tr = find_box(&ctx, "tr", 0);
        eb_layout_box_t *td = find_box(&ctx, "td", 0);
        ASSERT(table && tr && td);
        int p = pads[k];
        ASSERT(td->style.padding.top == p && td->style.padding.bottom == p);
        ASSERT(td->y == tr->y + p);
        ASSERT(tr->height == td->style.font_size + 4 + 2 * p);
        ASSERT(td->y + td->height + p == tr->y + tr->height);
        ASSERT(table->height == tr->height + table->style.padding.top + table->style.padding.bottom);
        eb_dom_destroy(dom);
    }
}

/* Cells in one row with different padding: the row is as tall as the
 * tallest padded cell, and the next row starts right below it. */
TEST(test_table_row_height_uses_tallest_padded_cell) {
    const char *html =
        "<table><tr><td style=\"padding:2px\">a</td><td style=\"padding:12px\">b</td></tr>"
        "<tr><td style=\"padding:0px\">c</td></tr></table>";
    eb_dom_node_t *dom = eb_html_parse(html, strlen(html));
    ASSERT(dom != NULL);
    eb_stylesheet_t ss;
    eb_css_init_stylesheet(&ss);
    eb_layout_context_t ctx;
    eb_layout_init(&ctx, 800, 480);
    eb_layout_box_t *root = eb_layout_build(&ctx, dom, &ss);
    ASSERT(root != NULL);
    eb_layout_compute(&ctx, root);
    eb_layout_box_t *tr0 = find_box(&ctx, "tr", 0);
    eb_layout_box_t *tr1 = find_box(&ctx, "tr", 1);
    eb_layout_box_t *b = find_box(&ctx, "td", 1);
    ASSERT(tr0 && tr1 && b);
    ASSERT(tr0->height == b->style.font_size + 4 + 24);
    ASSERT(tr1->y == tr0->y + tr0->height);
    eb_dom_destroy(dom);
}

int main(void) {
    printf("=== Layout Engine Tests ===\n");
    RUN(test_layout_init_800x480);
    RUN(test_layout_init_320x240);
    RUN(test_layout_init_1920x1080);
    RUN(test_build_simple_paragraph);
    RUN(test_hidden_attribute);
    RUN(test_build_nested_divs);
    RUN(test_nested_content_of_a_table_cell);
    RUN(test_build_display_none_skipped);
    RUN(test_build_null_dom);
    RUN(test_build_null_context);
    RUN(test_compute_block_width);
    RUN(test_text_width_counts_characters);
    RUN(test_compute_block_stacking);
    RUN(test_compute_margin_spacing);
    RUN(test_compute_padding);
    RUN(test_compute_fixed_width);
    RUN(test_compute_fixed_height);
    RUN(test_compute_null);
    RUN(test_layout_blog_post);
    RUN(test_layout_with_css);
    RUN(test_layout_small_viewport);
    RUN(test_table_cell_padding_counted_once);
    RUN(test_table_row_height_uses_tallest_padded_cell);
    printf("\nResults: %d passed, %d failed\n", s_pass, s_fail);
    return s_fail > 0 ? 1 : 0;
}
