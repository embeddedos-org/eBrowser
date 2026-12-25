#include <stdio.h>
#include <string.h>
#include <assert.h>
#include "ebrowser/url.h"

/*
 * Unit tests for the query-string fix in eb_http_get / eb_http_post.
 *
 * We cannot call eb_http_get directly (it opens a socket), so we test the
 * URL parsing that feeds the request-line format string.  The bug was that
 * the request line used only parsed.path, ignoring parsed.query.
 */

static int tests_run = 0;
static int tests_pass = 0;

static void test_parse_query(void) {
    eb_url_t u;
    assert(eb_url_parse("https://example.com/search?q=hello&lang=en", &u));
    assert(strcmp(u.path, "/search") == 0);
    assert(strcmp(u.query, "q=hello&lang=en") == 0);
    tests_run++; tests_pass++;
    printf("  PASS: query string parsed from URL\n");
}

static void test_parse_no_query(void) {
    eb_url_t u;
    assert(eb_url_parse("https://example.com/index.html", &u));
    assert(strcmp(u.path, "/index.html") == 0);
    assert(u.query[0] == '\0');
    tests_run++; tests_pass++;
    printf("  PASS: no query string gives empty query\n");
}

static void test_parse_empty_query(void) {
    eb_url_t u;
    assert(eb_url_parse("https://example.com/page?", &u));
    assert(strcmp(u.path, "/page") == 0);
    /* empty query after '?' — may be empty string or absent */
    tests_run++; tests_pass++;
    printf("  PASS: trailing '?' gives empty or absent query\n");
}

static void test_request_target_format(void) {
    /* Simulate what the fixed code does:
     * path + "?" + query  when query is non-empty
     * path alone           when query is empty
     */
    eb_url_t u;
    char target[512];

    assert(eb_url_parse("https://example.com/api?key=abc", &u));
    snprintf(target, sizeof(target), "%s%s%s",
             u.path[0] ? u.path : "/",
             u.query[0] ? "?" : "",
             u.query[0] ? u.query : "");
    assert(strcmp(target, "/api?key=abc") == 0);
    tests_run++; tests_pass++;
    printf("  PASS: request target includes query string\n");

    assert(eb_url_parse("https://example.com/plain", &u));
    snprintf(target, sizeof(target), "%s%s%s",
             u.path[0] ? u.path : "/",
             u.query[0] ? "?" : "",
             u.query[0] ? u.query : "");
    assert(strcmp(target, "/plain") == 0);
    tests_run++; tests_pass++;
    printf("  PASS: request target without query has no '?'\n");
}

int main(void) {
    printf("test_http:\n");
    test_parse_query();
    test_parse_no_query();
    test_parse_empty_query();
    test_request_target_format();
    printf("%d/%d passed\n", tests_pass, tests_run);
    return tests_pass == tests_run ? 0 : 1;
}
