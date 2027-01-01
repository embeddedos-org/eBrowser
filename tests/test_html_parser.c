// SPDX-License-Identifier: MIT
// Comprehensive HTML parser tests for eBrowser web browser
#include "eBrowser/html_parser.h"
#include <stdio.h>
#include <string.h>
#include <ctype.h>

static int s_pass = 0, s_fail = 0;
#define TEST(name) static void name(void)
#define RUN(name) do { printf("  %s... ", #name); name(); printf("PASS\n"); s_pass++; } while(0)
#define ASSERT(cond) do { if(!(cond)) { printf("FAIL: %s:%d: %s\n", __FILE__, __LINE__, #cond); s_fail++; return; } } while(0)

// --- Tokenizer ---

TEST(test_tokenizer_empty) {
    eb_tokenizer_t tok;
    eb_tokenizer_init(&tok, "", 0);
    eb_html_token_t t = eb_tokenizer_next(&tok);
    ASSERT(t.type == EB_TOK_EOF);
}

TEST(test_tokenizer_text_only) {
    const char *html = "Hello World";
    eb_tokenizer_t tok;
    eb_tokenizer_init(&tok, html, strlen(html));
    eb_html_token_t t = eb_tokenizer_next(&tok);
    ASSERT(t.type == EB_TOK_TEXT);
    ASSERT(strcmp(t.text, "Hello World") == 0);
    t = eb_tokenizer_next(&tok);
    ASSERT(t.type == EB_TOK_EOF);
}

TEST(test_tokenizer_start_tag) {
    const char *html = "<div>";
    eb_tokenizer_t tok;
    eb_tokenizer_init(&tok, html, strlen(html));
    eb_html_token_t t = eb_tokenizer_next(&tok);
    ASSERT(t.type == EB_TOK_START_TAG);
    ASSERT(strcmp(t.tag, "div") == 0);
}

TEST(test_tokenizer_end_tag) {
    const char *html = "</div>";
    eb_tokenizer_t tok;
    eb_tokenizer_init(&tok, html, strlen(html));
    eb_html_token_t t = eb_tokenizer_next(&tok);
    ASSERT(t.type == EB_TOK_END_TAG);
    ASSERT(strcmp(t.tag, "div") == 0);
}

TEST(test_tokenizer_self_closing) {
    const char *html = "<br/>";
    eb_tokenizer_t tok;
    eb_tokenizer_init(&tok, html, strlen(html));
    eb_html_token_t t = eb_tokenizer_next(&tok);
    ASSERT(t.type == EB_TOK_SELF_CLOSING_TAG);
    ASSERT(strcmp(t.tag, "br") == 0);
}

TEST(test_tokenizer_void_auto_close) {
    const char *html = "<br>";
    eb_tokenizer_t tok;
    eb_tokenizer_init(&tok, html, strlen(html));
    eb_html_token_t t = eb_tokenizer_next(&tok);
    ASSERT(t.type == EB_TOK_SELF_CLOSING_TAG);
    ASSERT(strcmp(t.tag, "br") == 0);
}

TEST(test_tokenizer_doctype) {
    const char *html = "<!DOCTYPE html>";
    eb_tokenizer_t tok;
    eb_tokenizer_init(&tok, html, strlen(html));
    eb_html_token_t t = eb_tokenizer_next(&tok);
    ASSERT(t.type == EB_TOK_DOCTYPE);
}

TEST(test_tokenizer_comment) {
    const char *html = "<!-- This is a comment -->";
    eb_tokenizer_t tok;
    eb_tokenizer_init(&tok, html, strlen(html));
    eb_html_token_t t = eb_tokenizer_next(&tok);
    ASSERT(t.type == EB_TOK_COMMENT);
    ASSERT(strstr(t.text, "This is a comment") != NULL);
}

TEST(test_tokenizer_attributes_double_quotes) {
    const char *html = "<a href=\"https://example.com\" class=\"link\">";
    eb_tokenizer_t tok;
    eb_tokenizer_init(&tok, html, strlen(html));
    eb_html_token_t t = eb_tokenizer_next(&tok);
    ASSERT(t.type == EB_TOK_START_TAG);
    ASSERT(strcmp(t.tag, "a") == 0);
    ASSERT(t.attr_count == 2);
    ASSERT(strcmp(t.attrs[0].name, "href") == 0);
    ASSERT(strcmp(t.attrs[0].value, "https://example.com") == 0);
    ASSERT(strcmp(t.attrs[1].name, "class") == 0);
    ASSERT(strcmp(t.attrs[1].value, "link") == 0);
}

TEST(test_tokenizer_attributes_single_quotes) {
    const char *html = "<a href='https://test.org'>";
    eb_tokenizer_t tok;
    eb_tokenizer_init(&tok, html, strlen(html));
    eb_html_token_t t = eb_tokenizer_next(&tok);
    ASSERT(t.type == EB_TOK_START_TAG);
    ASSERT(strcmp(t.attrs[0].value, "https://test.org") == 0);
}

TEST(test_tokenizer_unquoted_attr_with_slash) {
    /* An unquoted value ends at whitespace or '>', not at '/'. */
    const char *html = "<a href=/docs/intro class=nav>Docs</a>";
    eb_tokenizer_t tok;
    eb_tokenizer_init(&tok, html, strlen(html));
    eb_html_token_t t = eb_tokenizer_next(&tok);
    ASSERT(t.type == EB_TOK_START_TAG);
    ASSERT(strcmp(t.tag, "a") == 0);
    ASSERT(t.attr_count == 2);
    ASSERT(strcmp(t.attrs[0].name, "href") == 0);
    ASSERT(strcmp(t.attrs[0].value, "/docs/intro") == 0);
    ASSERT(strcmp(t.attrs[1].value, "nav") == 0);
    t = eb_tokenizer_next(&tok);
    ASSERT(t.type == EB_TOK_TEXT);
    ASSERT(strcmp(t.text, "Docs") == 0);
}

TEST(test_tokenizer_unquoted_attr_then_self_closing) {
    /* A '/' after whitespace still marks the tag self-closing. */
    const char *html = "<img src=img/logo.png alt=Logo />";
    eb_tokenizer_t tok;
    eb_tokenizer_init(&tok, html, strlen(html));
    eb_html_token_t t = eb_tokenizer_next(&tok);
    ASSERT(t.type == EB_TOK_SELF_CLOSING_TAG);
    ASSERT(t.attr_count == 2);
    ASSERT(strcmp(t.attrs[0].value, "img/logo.png") == 0);
    ASSERT(strcmp(t.attrs[1].value, "Logo") == 0);
    ASSERT(eb_tokenizer_next(&tok).type == EB_TOK_EOF);
}

TEST(test_tokenizer_case_insensitive_tags) {
    const char *html = "<DIV><P>text</P></DIV>";
    eb_tokenizer_t tok;
    eb_tokenizer_init(&tok, html, strlen(html));
    eb_html_token_t t = eb_tokenizer_next(&tok);
    ASSERT(strcmp(t.tag, "div") == 0);
    t = eb_tokenizer_next(&tok);
    ASSERT(strcmp(t.tag, "p") == 0);
}

// --- Void Elements ---

TEST(test_void_elements_list) {
    const char *voids[] = {"area","base","br","col","embed","hr","img","input","link","meta","param","source","track","wbr",NULL};
    for (int i = 0; voids[i]; i++) {
        ASSERT(eb_html_is_void_element(voids[i]) == true);
    }
}

TEST(test_non_void_elements) {
    const char *non_voids[] = {"div","span","p","a","table","body","html","head","form","button","select",NULL};
    for (int i = 0; non_voids[i]; i++) {
        ASSERT(eb_html_is_void_element(non_voids[i]) == false);
    }
}

// --- Full Parsing ---

TEST(test_parse_null) {
    ASSERT(eb_html_parse(NULL, 0) == NULL);
    ASSERT(eb_html_parse("", 0) == NULL);
}

TEST(test_parse_minimal_html) {
    const char *html = "<html><body><p>Hello</p></body></html>";
    eb_dom_node_t *doc = eb_html_parse(html, strlen(html));
    ASSERT(doc != NULL);
    ASSERT(doc->type == EB_NODE_DOCUMENT);
    eb_dom_node_t *p = eb_dom_find_by_tag(doc, "p");
    ASSERT(p != NULL);
    ASSERT(p->child_count == 1);
    ASSERT(p->children[0]->type == EB_NODE_TEXT);
    ASSERT(strstr(p->children[0]->text, "Hello") != NULL);
    eb_dom_destroy(doc);
}

TEST(test_parse_full_html5_page) {
    const char *html =
        "<!DOCTYPE html>"
        "<html lang=\"en\">"
        "<head>"
        "<meta charset=\"UTF-8\">"
        "<title>Test Page</title>"
        "</head>"
        "<body>"
        "<h1>Welcome</h1>"
        "<p>This is a <strong>test</strong> page.</p>"
        "<img src=\"logo.png\" alt=\"Logo\">"
        "<a href=\"/about\">About Us</a>"
        "</body>"
        "</html>";
    eb_dom_node_t *doc = eb_html_parse(html, strlen(html));
    ASSERT(doc != NULL);

    eb_dom_node_t *title = eb_dom_find_by_tag(doc, "title");
    ASSERT(title != NULL);
    ASSERT(title->child_count == 1);
    ASSERT(strstr(title->children[0]->text, "Test Page") != NULL);

    eb_dom_node_t *h1 = eb_dom_find_by_tag(doc, "h1");
    ASSERT(h1 != NULL);

    eb_dom_node_t *img = eb_dom_find_by_tag(doc, "img");
    ASSERT(img != NULL);
    ASSERT(strcmp(eb_dom_get_attribute(img, "src"), "logo.png") == 0);
    ASSERT(strcmp(eb_dom_get_attribute(img, "alt"), "Logo") == 0);

    eb_dom_node_t *a = eb_dom_find_by_tag(doc, "a");
    ASSERT(a != NULL);
    ASSERT(strcmp(eb_dom_get_attribute(a, "href"), "/about") == 0);

    eb_dom_node_t *strong = eb_dom_find_by_tag(doc, "strong");
    ASSERT(strong != NULL);

    eb_dom_destroy(doc);
}

TEST(test_parse_nested_divs) {
    const char *html =
        "<div id=\"outer\">"
        "  <div id=\"middle\">"
        "    <div id=\"inner\">"
        "      <span>Deep content</span>"
        "    </div>"
        "  </div>"
        "</div>";
    eb_dom_node_t *doc = eb_html_parse(html, strlen(html));
    ASSERT(doc != NULL);
    eb_dom_node_t *outer = eb_dom_find_by_id(doc, "outer");
    ASSERT(outer != NULL);
    eb_dom_node_t *inner = eb_dom_find_by_id(doc, "inner");
    ASSERT(inner != NULL);
    eb_dom_node_t *span = eb_dom_find_by_tag(doc, "span");
    ASSERT(span != NULL);
    ASSERT(span->parent != NULL);
    eb_dom_destroy(doc);
}

TEST(test_parse_void_elements_in_context) {
    const char *html =
        "<p>Line 1<br>Line 2<br>Line 3</p>"
        "<hr>"
        "<img src=\"test.png\">";
    eb_dom_node_t *doc = eb_html_parse(html, strlen(html));
    ASSERT(doc != NULL);
    eb_dom_node_t *p = eb_dom_find_by_tag(doc, "p");
    ASSERT(p != NULL);
    ASSERT(p->child_count == 5);
    ASSERT(strcmp(p->children[1]->tag, "br") == 0);
    ASSERT(strcmp(p->children[3]->tag, "br") == 0);
    eb_dom_node_t *hr = eb_dom_find_by_tag(doc, "hr");
    ASSERT(hr != NULL);
    eb_dom_node_t *img = eb_dom_find_by_tag(doc, "img");
    ASSERT(img != NULL);
    eb_dom_destroy(doc);
}

TEST(test_parse_list) {
    const char *html =
        "<ul>"
        "  <li>Item 1</li>"
        "  <li>Item 2</li>"
        "  <li>Item 3</li>"
        "</ul>";
    eb_dom_node_t *doc = eb_html_parse(html, strlen(html));
    ASSERT(doc != NULL);
    eb_dom_node_t *ul = eb_dom_find_by_tag(doc, "ul");
    ASSERT(ul != NULL);
    int li_count = 0;
    for (int i = 0; i < ul->child_count; i++) {
        if (ul->children[i]->type == EB_NODE_ELEMENT && strcmp(ul->children[i]->tag, "li") == 0)
            li_count++;
    }
    ASSERT(li_count == 3);
    eb_dom_destroy(doc);
}

TEST(test_parse_table) {
    const char *html =
        "<table>"
        "<tr><th>Name</th><th>Age</th></tr>"
        "<tr><td>Alice</td><td>30</td></tr>"
        "<tr><td>Bob</td><td>25</td></tr>"
        "</table>";
    eb_dom_node_t *doc = eb_html_parse(html, strlen(html));
    ASSERT(doc != NULL);
    eb_dom_node_t *table = eb_dom_find_by_tag(doc, "table");
    ASSERT(table != NULL);
    eb_dom_node_t *th = eb_dom_find_by_tag(doc, "th");
    ASSERT(th != NULL);
    eb_dom_node_t *td = eb_dom_find_by_tag(doc, "td");
    ASSERT(td != NULL);
    eb_dom_destroy(doc);
}

TEST(test_parse_form) {
    const char *html =
        "<form action=\"/submit\" method=\"POST\">"
        "<input type=\"text\" name=\"user\" placeholder=\"Username\">"
        "<input type=\"password\" name=\"pass\">"
        "<button type=\"submit\">Login</button>"
        "</form>";
    eb_dom_node_t *doc = eb_html_parse(html, strlen(html));
    ASSERT(doc != NULL);
    eb_dom_node_t *form = eb_dom_find_by_tag(doc, "form");
    ASSERT(form != NULL);
    ASSERT(strcmp(eb_dom_get_attribute(form, "action"), "/submit") == 0);
    ASSERT(strcmp(eb_dom_get_attribute(form, "method"), "post") == 0 ||
           strcmp(eb_dom_get_attribute(form, "method"), "POST") == 0);
    eb_dom_destroy(doc);
}

TEST(test_parse_comments_preserved) {
    const char *html = "<div><!-- nav --><nav>Menu</nav><!-- footer --><footer>End</footer></div>";
    eb_dom_node_t *doc = eb_html_parse(html, strlen(html));
    ASSERT(doc != NULL);
    eb_dom_node_t *div = eb_dom_find_by_tag(doc, "div");
    ASSERT(div != NULL);
    int comment_count = 0;
    for (int i = 0; i < div->child_count; i++) {
        if (div->children[i]->type == EB_NODE_COMMENT) comment_count++;
    }
    ASSERT(comment_count == 2);
    eb_dom_destroy(doc);
}

TEST(test_tag_name_ends_at_space_slash_or_gt) {
    const char *html = "<o:p>x</o:p><b:if cond='1'>y</b:if><my-custom-element-with-a-long-nameid=x>z</p>";
    eb_dom_node_t *doc = eb_html_parse(html, strlen(html));
    ASSERT(doc != NULL);
    ASSERT(doc->child_count == 3);
    ASSERT(strcmp(doc->children[0]->tag, "o:p") == 0);
    ASSERT(doc->children[0]->attr_count == 0);
    ASSERT(strcmp(doc->children[1]->tag, "b:if") == 0);
    ASSERT(doc->children[1]->attr_count == 1);
    ASSERT(strcmp(doc->children[2]->tag, "my-custom-element-with-a-long-n") == 0);
    ASSERT(doc->children[2]->attr_count == 0);
    eb_dom_destroy(doc);
}

TEST(test_parse_inline_styles) {
    const char *html = "<div style=\"color:red;background:#fff;margin:10px\">Styled</div>";
    eb_dom_node_t *doc = eb_html_parse(html, strlen(html));
    ASSERT(doc != NULL);
    eb_dom_node_t *div = eb_dom_find_by_tag(doc, "div");
    ASSERT(div != NULL);
    const char *style = eb_dom_get_attribute(div, "style");
    ASSERT(style != NULL);
    ASSERT(strstr(style, "color:red") != NULL);
    eb_dom_destroy(doc);
}

TEST(test_parse_data_attributes) {
    const char *html = "<div data-id=\"42\" data-name=\"test\" data-active=\"true\">Data</div>";
    eb_dom_node_t *doc = eb_html_parse(html, strlen(html));
    ASSERT(doc != NULL);
    eb_dom_node_t *div = eb_dom_find_by_tag(doc, "div");
    ASSERT(div != NULL);
    ASSERT(strcmp(eb_dom_get_attribute(div, "data-id"), "42") == 0);
    ASSERT(strcmp(eb_dom_get_attribute(div, "data-name"), "test") == 0);
    ASSERT(strcmp(eb_dom_get_attribute(div, "data-active"), "true") == 0);
    eb_dom_destroy(doc);
}

TEST(test_parse_unquoted_link) {
    const char *html = "<p><a href=/about>About us</a> and more</p>";
    eb_dom_node_t *doc = eb_html_parse(html, strlen(html));
    ASSERT(doc != NULL);
    eb_dom_node_t *a = eb_dom_find_by_tag(doc, "a");
    ASSERT(a != NULL);
    const char *href = eb_dom_get_attribute(a, "href");
    ASSERT(href != NULL && strcmp(href, "/about") == 0);
    ASSERT(a->child_count == 1);
    ASSERT(strcmp(a->children[0]->text, "About us") == 0);
    eb_dom_destroy(doc);
}

TEST(test_parse_whitespace_handling) {
    const char *html = "<p>   Hello   World   </p>";
    eb_dom_node_t *doc = eb_html_parse(html, strlen(html));
    ASSERT(doc != NULL);
    eb_dom_node_t *p = eb_dom_find_by_tag(doc, "p");
    ASSERT(p != NULL);
    ASSERT(p->child_count >= 1);
    eb_dom_destroy(doc);
}

TEST(test_parse_empty_tags) {
    const char *html = "<div></div><span></span><p></p>";
    eb_dom_node_t *doc = eb_html_parse(html, strlen(html));
    ASSERT(doc != NULL);
    eb_dom_node_t *div = eb_dom_find_by_tag(doc, "div");
    ASSERT(div != NULL);
    ASSERT(div->child_count == 0);
    eb_dom_destroy(doc);
}

TEST(test_parse_semantic_html5) {
    const char *html =
        "<header><nav><a href=\"/\">Home</a></nav></header>"
        "<main><article><section><h2>Title</h2><p>Content</p></section></article></main>"
        "<footer><p>Footer</p></footer>";
    eb_dom_node_t *doc = eb_html_parse(html, strlen(html));
    ASSERT(doc != NULL);
    ASSERT(eb_dom_find_by_tag(doc, "header") != NULL);
    ASSERT(eb_dom_find_by_tag(doc, "nav") != NULL);
    ASSERT(eb_dom_find_by_tag(doc, "main") != NULL);
    ASSERT(eb_dom_find_by_tag(doc, "article") != NULL);
    ASSERT(eb_dom_find_by_tag(doc, "section") != NULL);
    ASSERT(eb_dom_find_by_tag(doc, "footer") != NULL);
    eb_dom_destroy(doc);
}

TEST(test_tokenizer_lt_not_followed_by_tag_name_is_text) {
    /* "<" opens a tag only before a letter, "/", "!" or "?"; otherwise it
     * is part of the text (HTML "tag open state"). */
    const char *cases[] = { "a < b", "x <= y", "1<2", "<3 love", "ends with <", "<<", "< >" };
    for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
        eb_tokenizer_t tok;
        eb_tokenizer_init(&tok, cases[i], strlen(cases[i]));
        eb_html_token_t t = eb_tokenizer_next(&tok);
        ASSERT(t.type == EB_TOK_TEXT);
        ASSERT(strcmp(t.text, cases[i]) == 0);
        t = eb_tokenizer_next(&tok);
        ASSERT(t.type == EB_TOK_EOF);
    }
}

TEST(test_tokenizer_lt_text_then_tag) {
    const char *html = "a < b<i>c</i>";
    eb_tokenizer_t tok;
    eb_tokenizer_init(&tok, html, strlen(html));
    eb_html_token_t t = eb_tokenizer_next(&tok);
    ASSERT(t.type == EB_TOK_TEXT);
    ASSERT(strcmp(t.text, "a < b") == 0);
    t = eb_tokenizer_next(&tok);
    ASSERT(t.type == EB_TOK_START_TAG);
    ASSERT(strcmp(t.tag, "i") == 0);
    t = eb_tokenizer_next(&tok);
    ASSERT(t.type == EB_TOK_TEXT);
    ASSERT(strcmp(t.text, "c") == 0);
    t = eb_tokenizer_next(&tok);
    ASSERT(t.type == EB_TOK_END_TAG);
    ASSERT(strcmp(t.tag, "i") == 0);
}

TEST(test_parse_lt_in_text_keeps_text) {
    const char *html = "<p>if x < 5 and y > 3 then</p><p>next</p>";
    eb_dom_node_t *doc = eb_html_parse(html, strlen(html));
    ASSERT(doc != NULL);
    eb_dom_node_t *p = eb_dom_find_by_tag(doc, "p");
    ASSERT(p != NULL);
    ASSERT(p->child_count == 1);
    ASSERT(p->children[0]->type == EB_NODE_TEXT);
    ASSERT(strcmp(p->children[0]->text, "if x < 5 and y > 3 then") == 0);
    /* Both paragraphs stay top-level siblings. */
    eb_dom_node_t *body = p->parent;
    ASSERT(body != NULL);
    int paragraphs = 0;
    for (int i = 0; i < body->child_count; i++)
        if (body->children[i]->type == EB_NODE_ELEMENT &&
            strcmp(body->children[i]->tag, "p") == 0) paragraphs++;
    ASSERT(paragraphs == 2);
    eb_dom_destroy(doc);
}

TEST(test_comment_endings) {
    static const char *const pages[] = {
        "<!--><p>text</p>", "<!---><p>text</p>", "<!----><p>text</p>", "<!-- a --!><p>text</p>", "<!-- a > b --><p>text</p>"
    };
    for (size_t i = 0; i < sizeof(pages) / sizeof(pages[0]); i++) {
        eb_dom_node_t *doc = eb_html_parse(pages[i], strlen(pages[i]));
        ASSERT(doc != NULL);
        ASSERT(doc->child_count == 2);
        ASSERT(doc->children[0]->type == EB_NODE_COMMENT);
        ASSERT(strcmp(doc->children[1]->tag, "p") == 0);
        eb_dom_destroy(doc);
    }
}

/* What the tokenizer makes of one input, one token per line, for exact
 * comparison: T=text, S=start tag, E=end tag, C=comment. */
static void token_trace(const char *html, char *out, size_t max) {
    eb_tokenizer_t tok;
    eb_tokenizer_init(&tok, html, strlen(html));
    size_t n = 0;
    out[0] = '\0';
    for (;;) {
        eb_html_token_t t = eb_tokenizer_next(&tok);
        if (t.type == EB_TOK_EOF) break;
        const char *kind = t.type == EB_TOK_TEXT ? "T" :
                           t.type == EB_TOK_START_TAG ? "S" :
                           t.type == EB_TOK_END_TAG ? "E" :
                           t.type == EB_TOK_COMMENT ? "C" : "?";
        const char *data = (t.type == EB_TOK_TEXT || t.type == EB_TOK_COMMENT) ? t.text : t.tag;
        int w = snprintf(out + n, max - n, "%s(%s)", kind, data);
        if (w < 0 || (size_t)w >= max - n) break;
        n += (size_t)w;
    }
}

TEST(test_tokenizer_end_tag_open_without_name) {
    /* HTML "end tag open state": "</" at the end of the input is text, "</>"
     * emits nothing, and "</" before anything but a letter is a bogus comment.
     * None of them is an end tag with an empty name. */
    static const struct { const char *html; const char *want; } cases[] = {
        { "a </",        "T(a </)" },
        { "</",          "T(</)" },
        { "a </>",       "T(a )" },
        { "a </> b",     "T(a )T( b)" },
        { "</></>x",     "T(x)" },
        { "</>",         "" },
        { "a </ b",      "T(a )C( b)" },
        { "a </ b> c",   "T(a )C( b)T( c)" },
        { "a </3> c",    "T(a )C(3)T( c)" },
        { "a</b>c",      "T(a)E(b)T(c)" },
    };
    for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
        char got[256];
        token_trace(cases[i].html, got, sizeof(got));
        if (strcmp(got, cases[i].want) != 0)
            printf("\n    input \"%s\": got %s, want %s\n", cases[i].html, got, cases[i].want);
        ASSERT(strcmp(got, cases[i].want) == 0);
    }
}

TEST(test_tokenizer_bogus_comment) {
    /* "<!" that opens neither a DOCTYPE nor "<!--", and every "<?", is a
     * bogus comment running to the next '>' or the end of the input. It is
     * not a start tag with an empty name. */
    static const struct { const char *html; const char *want; } cases[] = {
        { "a <!x",                  "T(a )C(x)" },
        { "a <!x> b",               "T(a )C(x)T( b)" },
        { "a <?x",                  "T(a )C(?x)" },
        { "a <?x?> b",              "T(a )C(?x?)T( b)" },
        { "<?xml version=\"1.0\"?><p>", "C(?xml version=\"1.0\"?)S(p)" },
        { "<![CDATA[x]]>y",         "C([CDATA[x]])T(y)" },
        { "<!>x",                   "C()T(x)" },
        { "<!",                     "C()" },
        { "<?",                     "C(?)" },
        { "<!-- c -->x",            "C( c )T(x)" },
    };
    for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
        char got[256];
        token_trace(cases[i].html, got, sizeof(got));
        if (strcmp(got, cases[i].want) != 0)
            printf("\n    input \"%s\": got %s, want %s\n", cases[i].html, got, cases[i].want);
        ASSERT(strcmp(got, cases[i].want) == 0);
    }
}

TEST(test_tokenizer_bogus_comment_longer_than_token) {
    /* A bogus comment longer than the token's text buffer is consumed whole:
     * the part that does not fit is dropped, not re-read as markup. */
    static char html[EB_DOM_MAX_TEXT_LEN * 2 + 16];
    size_t n = 0;
    html[n++] = '<'; html[n++] = '?';
    while (n < EB_DOM_MAX_TEXT_LEN * 2) html[n++] = 'x';
    memcpy(html + n, "<b>>tail", 8);
    n += 8;
    eb_tokenizer_t tok;
    eb_tokenizer_init(&tok, html, n);
    eb_html_token_t t = eb_tokenizer_next(&tok);
    ASSERT(t.type == EB_TOK_COMMENT);
    ASSERT(strlen(t.text) == EB_DOM_MAX_TEXT_LEN - 1);
    t = eb_tokenizer_next(&tok);
    ASSERT(t.type == EB_TOK_TEXT);
    ASSERT(strcmp(t.text, ">tail") == 0);
    t = eb_tokenizer_next(&tok);
    ASSERT(t.type == EB_TOK_EOF);
}

TEST(test_parse_markup_without_tag_name_keeps_structure) {
    /* An XML declaration or a stray "<!x>" used to become an element with an
     * empty tag name that swallowed the rest of the document as children. */
    const char *html = "<?xml version=\"1.0\"?><p>one <!x> two </> three</p><p>next</p>";
    eb_dom_node_t *doc = eb_html_parse(html, strlen(html));
    ASSERT(doc != NULL);
    ASSERT(eb_dom_find_by_tag(doc, "") == NULL);
    int paragraphs = 0, comments = 0;
    for (int i = 0; i < doc->child_count; i++) {
        if (doc->children[i]->type == EB_NODE_ELEMENT &&
            strcmp(doc->children[i]->tag, "p") == 0) paragraphs++;
        if (doc->children[i]->type == EB_NODE_COMMENT) comments++;
    }
    ASSERT(paragraphs == 2);
    ASSERT(comments == 1);
    eb_dom_node_t *p = eb_dom_find_by_tag(doc, "p");
    ASSERT(p != NULL);
    ASSERT(p->child_count == 4);
    ASSERT(p->children[0]->type == EB_NODE_TEXT);
    ASSERT(strcmp(p->children[0]->text, "one ") == 0);
    ASSERT(p->children[1]->type == EB_NODE_COMMENT);
    ASSERT(strcmp(p->children[1]->text, "x") == 0);
    ASSERT(p->children[2]->type == EB_NODE_TEXT);
    ASSERT(strcmp(p->children[2]->text, " two ") == 0);
    ASSERT(p->children[3]->type == EB_NODE_TEXT);
    ASSERT(strcmp(p->children[3]->text, " three") == 0);
    eb_dom_destroy(doc);
}

TEST(test_parse_trailing_end_tag_open_is_text) {
    const char *html = "<p>total </";
    eb_dom_node_t *doc = eb_html_parse(html, strlen(html));
    ASSERT(doc != NULL);
    eb_dom_node_t *p = eb_dom_find_by_tag(doc, "p");
    ASSERT(p != NULL);
    ASSERT(p->child_count == 1);
    ASSERT(p->children[0]->type == EB_NODE_TEXT);
    ASSERT(strcmp(p->children[0]->text, "total </") == 0);
    eb_dom_destroy(doc);
}

int main(void) {
    printf("=== HTML Parser Tests ===\n");
    RUN(test_tokenizer_empty);
    RUN(test_tokenizer_text_only);
    RUN(test_tokenizer_start_tag);
    RUN(test_tokenizer_end_tag);
    RUN(test_tokenizer_self_closing);
    RUN(test_tokenizer_void_auto_close);
    RUN(test_tokenizer_doctype);
    RUN(test_tag_name_ends_at_space_slash_or_gt);
    RUN(test_tokenizer_comment);
    RUN(test_tokenizer_attributes_double_quotes);
    RUN(test_tokenizer_attributes_single_quotes);
    RUN(test_tokenizer_unquoted_attr_with_slash);
    RUN(test_tokenizer_unquoted_attr_then_self_closing);
    RUN(test_tokenizer_case_insensitive_tags);
    RUN(test_void_elements_list);
    RUN(test_non_void_elements);
    RUN(test_parse_null);
    RUN(test_parse_minimal_html);
    RUN(test_parse_full_html5_page);
    RUN(test_parse_nested_divs);
    RUN(test_parse_void_elements_in_context);
    RUN(test_parse_list);
    RUN(test_parse_table);
    RUN(test_comment_endings);
    RUN(test_parse_form);
    RUN(test_parse_comments_preserved);
    RUN(test_parse_inline_styles);
    RUN(test_parse_data_attributes);
    RUN(test_parse_unquoted_link);
    RUN(test_parse_whitespace_handling);
    RUN(test_parse_empty_tags);
    RUN(test_parse_semantic_html5);
    RUN(test_tokenizer_lt_not_followed_by_tag_name_is_text);
    RUN(test_tokenizer_lt_text_then_tag);
    RUN(test_parse_lt_in_text_keeps_text);
    RUN(test_tokenizer_end_tag_open_without_name);
    RUN(test_tokenizer_bogus_comment);
    RUN(test_tokenizer_bogus_comment_longer_than_token);
    RUN(test_parse_markup_without_tag_name_keeps_structure);
    RUN(test_parse_trailing_end_tag_open_is_text);
    printf("\nResults: %d passed, %d failed\n", s_pass, s_fail);
    return s_fail > 0 ? 1 : 0;
}
