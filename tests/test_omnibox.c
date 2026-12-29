// SPDX-License-Identifier: MIT
// Omnibox input classification: what becomes a URL and what becomes a search.
#include "eBrowser/omnibox.h"
#include <stdio.h>
#include <string.h>

static int s_pass = 0, s_fail = 0;

#define SEARCH "https://search.test/?q="

static void expect(const char *input, const char *want) {
    char out[512];
    bool ok = eb_omnibox_normalize(input, out, sizeof(out), SEARCH);
    if (ok && strcmp(out, want) == 0) {
        s_pass++;
        return;
    }
    s_fail++;
    printf("  FAIL: \"%s\" -> \"%s\" (ok=%d), expected \"%s\"\n",
           input, ok ? out : "", ok, want);
}

static void test_host_port_without_dot(void) {
    printf("host:port without a dot is a URL\n");
    expect("intranet:8080/", "https://intranet:8080/");
    expect("nas:5000", "https://nas:5000");
    expect("myhost:8080/admin?x=1#top", "https://myhost:8080/admin?x=1#top");
    expect("build-01:65535", "https://build-01:65535");
    expect("LOCALHOST:3000", "https://LOCALHOST:3000");
}

static void test_not_a_host_port(void) {
    printf("other colon forms stay searches\n");
    expect("foo:bar", SEARCH "foo%3Abar");
    expect("foo:", SEARCH "foo%3A");
    expect(":8080", SEARCH "%3A8080");
    expect("host:65536", SEARCH "host%3A65536");
    expect("host:123456", SEARCH "host%3A123456");
    expect("host:80:90", SEARCH "host%3A80%3A90");
    expect("-:80", SEARCH "-%3A80");
    expect("a b:80", SEARCH "a+b%3A80");
    expect("host:0", SEARCH "host%3A0");
    expect("host:00000", SEARCH "host%3A00000");
}

static void test_digits_only_label(void) {
    printf("an all-digit label is not a host\n");
    expect("10:30", SEARCH "10%3A30");
    expect("3:16", SEARCH "3%3A16");
    expect("16:9", SEARCH "16%3A9");
    expect("24:7", SEARCH "24%3A7");
    expect("1:0", SEARCH "1%3A0");
}

static void test_brackets(void) {
    printf("only an IPv6 literal in brackets is a host\n");
    expect("[todo]", SEARCH "%5Btodo%5D");
    expect("[solved]printf", SEARCH "%5Bsolved%5Dprintf");
    expect("[", SEARCH "%5B");
    expect("[2001:db8::1]/x", "https://[2001:db8::1]/x");
    expect("[::1]", "https://[::1]");
    expect("[::ffff:10.0.0.1]:81", "https://[::ffff:10.0.0.1]:81");
}

static void test_scheme_names(void) {
    printf("scheme names followed by digits stay searches\n");
    expect("tel:123", SEARCH "tel%3A123");
    expect("mailto:123", SEARCH "mailto%3A123");
    expect("data:123", SEARCH "data%3A123");
    expect("javascript:1", SEARCH "javascript%3A1");
    expect("JavaScript:1", SEARCH "JavaScript%3A1");
    expect("file:80", SEARCH "file%3A80");
    expect("telnet-box:23", "https://telnet-box:23");
}

static void test_existing_behaviour(void) {
    printf("existing classification is unchanged\n");
    expect("localhost", "https://localhost");
    expect("localhost:3000", "https://localhost:3000");
    expect("example.com", "https://example.com");
    expect("example.com:8080/path", "https://example.com:8080/path");
    expect("127.0.0.1:8000", "https://127.0.0.1:8000");
    expect("[::1]:8080", "https://[::1]:8080");
    expect("http://intranet:8080/", "http://intranet:8080/");
    expect("about:blank", "about:blank");
    expect("intranet", SEARCH "intranet");
    expect("what is this", SEARCH "what+is+this");
}

static void test_too_long_input_fails(void) {
    printf("input that does not fit is an error, not a shorter address\n");
    char out[32], big[3000];
    s_fail += eb_omnibox_normalize("https://example.com/account/12345", out, sizeof(out), SEARCH);
    s_fail += eb_omnibox_normalize("a search with many words", out, sizeof(out), SEARCH);
    memset(big, 'a', sizeof(big) - 1);
    big[sizeof(big) - 1] = '\0';
    memcpy(big, "https://", 8);
    static char large[4096];
    s_fail += eb_omnibox_normalize(big, large, sizeof(large), SEARCH);
    s_pass += 3;
    if (s_fail) printf("  FAIL: a cut-off result was returned\n");
    expect("https://example.com/account/12345", "https://example.com/account/12345");
}

int main(void) {
    printf("=== omnibox tests ===\n");
    test_host_port_without_dot();
    test_not_a_host_port();
    test_digits_only_label();
    test_brackets();
    test_scheme_names();
    test_existing_behaviour();
    test_too_long_input_fails();
    printf("%d passed, %d failed\n", s_pass, s_fail);
    return s_fail ? 1 : 0;
}
