// SPDX-License-Identifier: MIT
// ASCII classification helpers: the answers of <ctype.h> in the "C" locale,
// given in every locale.
#include "eBrowser/ascii.h"
#include "eBrowser/html_parser.h"
#include <ctype.h>
#include <locale.h>
#include <stdio.h>
#include <string.h>

static int s_pass = 0, s_fail = 0;
#define TEST(name) static void name(void)
#define RUN(name) do { printf("  %s... ", #name); name(); printf("PASS\n"); s_pass++; } while(0)
#define ASSERT(cond) do { if(!(cond)) { printf("FAIL: %s:%d: %s\n", __FILE__, __LINE__, #cond); s_fail++; return; } } while(0)

TEST(test_helpers_match_ctype_in_c_locale) {
    ASSERT(setlocale(LC_ALL, "C") != NULL);
    /* EOF and every unsigned char value: the whole domain of <ctype.h>. */
    for (int c = -1; c <= 255; c++) {
        ASSERT(eb_is_ascii_alpha(c) == (isalpha(c) != 0));
        ASSERT(eb_is_ascii_digit(c) == (isdigit(c) != 0));
        ASSERT(eb_is_ascii_alnum(c) == (isalnum(c) != 0));
        ASSERT(eb_is_ascii_xdigit(c) == (isxdigit(c) != 0));
        ASSERT(eb_is_ascii_space(c) == (isspace(c) != 0));
        ASSERT(eb_ascii_tolower(c) == tolower(c));
    }
}

TEST(test_helpers_outside_ascii) {
    /* A negative char, EOF, a high-bit byte and values past unsigned char:
     * never classified, never changed, and no undefined behaviour. */
    for (int c = -300; c <= 600; c++) {
        if (c >= 0 && c <= 127) continue;
        ASSERT(!eb_is_ascii_alpha(c));
        ASSERT(!eb_is_ascii_digit(c));
        ASSERT(!eb_is_ascii_alnum(c));
        ASSERT(!eb_is_ascii_xdigit(c));
        ASSERT(!eb_is_ascii_space(c));
        ASSERT(eb_ascii_tolower(c) == c);
    }
}

TEST(test_helpers_ascii_sets) {
    for (int c = 0; c <= 127; c++) {
        bool upper = c >= 'A' && c <= 'Z', lower = c >= 'a' && c <= 'z';
        bool digit = c >= '0' && c <= '9';
        ASSERT(eb_is_ascii_alpha(c) == (upper || lower));
        ASSERT(eb_is_ascii_digit(c) == digit);
        ASSERT(eb_is_ascii_alnum(c) == (upper || lower || digit));
        ASSERT(eb_is_ascii_xdigit(c) == (digit || (c >= 'A' && c <= 'F') || (c >= 'a' && c <= 'f')));
        ASSERT(eb_is_ascii_space(c) == (strchr(" \t\n\v\f\r", c) != NULL && c != 0));
        ASSERT(eb_ascii_tolower(c) == (upper ? c + 32 : c));
    }
}

/* Switch to a locale in which <ctype.h> treats some byte >= 0x80 as a letter
 * or a space, or lowercases 'I' to something other than 'i'. Returns its
 * name, or NULL when the host has none installed. */
static const char *enter_single_byte_locale(void) {
    static const char *names[] = {
        "en_US.ISO8859-1", "en_US.ISO-8859-1", "en_US.iso88591",
        "de_DE.ISO8859-1", "de_DE.ISO-8859-1", "de_DE.iso88591",
        "fr_FR.ISO8859-1", "fr_FR.ISO-8859-1", "fr_FR.iso88591",
        "tr_TR.ISO8859-9", "tr_TR.ISO-8859-9", "tr_TR.iso88599",
    };
    for (size_t i = 0; i < sizeof(names) / sizeof(names[0]); i++) {
        if (!setlocale(LC_ALL, names[i])) continue;
        if (isalpha(0xE9) || isspace(0xA0) || tolower('I') != 'i') return names[i];
    }
    setlocale(LC_ALL, "C");
    return NULL;
}

TEST(test_helpers_ignore_locale) {
    const char *name = enter_single_byte_locale();
    if (!name) { printf("(skipped: no single-byte locale installed) "); return; }
    printf("(%s) ", name);
    for (int c = -1; c <= 255; c++) {
        bool ascii = c >= 0 && c <= 127;
        bool upper = c >= 'A' && c <= 'Z', lower = c >= 'a' && c <= 'z';
        bool ok = eb_is_ascii_alpha(c) == (upper || lower) &&
                  (ascii || (!eb_is_ascii_alnum(c) && !eb_is_ascii_space(c) &&
                             !eb_is_ascii_digit(c) && !eb_is_ascii_xdigit(c))) &&
                  eb_ascii_tolower(c) == (upper ? c + 32 : c);
        if (!ok) setlocale(LC_ALL, "C");
        ASSERT(ok);
    }
    setlocale(LC_ALL, "C");
}

/* Every token of one input, attributes included, as one string. */
static void token_trace(const char *html, char *out, size_t max) {
    eb_tokenizer_t tok;
    eb_tokenizer_init(&tok, html, strlen(html));
    size_t n = 0;
    out[0] = '\0';
    for (;;) {
        eb_html_token_t t = eb_tokenizer_next(&tok);
        if (t.type == EB_TOK_EOF) break;
        int w = snprintf(out + n, max - n, "[%d|%s|%s", (int)t.type, t.tag, t.text);
        if (w < 0 || (size_t)w >= max - n) break;
        n += (size_t)w;
        for (int i = 0; i < t.attr_count; i++) {
            w = snprintf(out + n, max - n, "|%s=%s", t.attrs[i].name, t.attrs[i].value);
            if (w < 0 || (size_t)w >= max - n) break;
            n += (size_t)w;
        }
        if (n + 2 < max) { out[n++] = ']'; out[n] = '\0'; }
    }
}

TEST(test_tokenizer_ignores_locale) {
    /* Bytes >= 0x80 are UTF-8 text to the tokenizer. In a Latin-1 locale
     * <ctype.h> calls 0xE9 and 0xC9 letters and 0xA0 a space, which used to
     * turn "<" + such a byte into a tag and to rewrite bytes of names. */
    static const char *inputs[] = {
        "a <\xE9 b",
        "<\xC9L>x",
        "price <\xC3\xA9t\xC3\xA9>",
        "<p\xC9 CLASS\xC9=v\xA0w>x</p>",
        "<DIV\xA0ID=a>y</DIV\xC9>",
        "<a href=/caf\xC3\xA9 TITLE=\"\xC3\x89t\xC3\xA9\">z</a>",
    };
    enum { N = sizeof(inputs) / sizeof(inputs[0]) };
    static char in_c[N][512], in_locale[N][512];
    ASSERT(setlocale(LC_ALL, "C") != NULL);
    for (int i = 0; i < N; i++) token_trace(inputs[i], in_c[i], sizeof(in_c[i]));
    /* In the "C" locale: "<" + a high-bit byte is text. */
    ASSERT(strcmp(in_c[0], "[4||a <\xE9 b]") == 0);
    ASSERT(strcmp(in_c[1], "[4||<\xC9L>x]") == 0);
    const char *name = enter_single_byte_locale();
    if (!name) { printf("(skipped: no single-byte locale installed) "); return; }
    printf("(%s) ", name);
    for (int i = 0; i < N; i++) token_trace(inputs[i], in_locale[i], sizeof(in_locale[i]));
    setlocale(LC_ALL, "C");
    for (int i = 0; i < N; i++) {
        if (strcmp(in_c[i], in_locale[i]) != 0)
            printf("\n    input %d: \"C\" gives %s, %s gives %s\n", i, in_c[i], name, in_locale[i]);
        ASSERT(strcmp(in_c[i], in_locale[i]) == 0);
    }
}

int main(void) {
    printf("=== ASCII Helper Tests ===\n");
    RUN(test_helpers_match_ctype_in_c_locale);
    RUN(test_helpers_outside_ascii);
    RUN(test_helpers_ascii_sets);
    RUN(test_helpers_ignore_locale);
    RUN(test_tokenizer_ignores_locale);
    printf("\nResults: %d passed, %d failed\n", s_pass, s_fail);
    return s_fail > 0 ? 1 : 0;
}
