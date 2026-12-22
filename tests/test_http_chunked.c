// SPDX-License-Identifier: MIT
#include "../src/network/http.c"
#include <stdio.h>
#include <string.h>

static int s_pass = 0, s_fail = 0;
#define TEST(name) static void name(void)
#define RUN(name) do { int f0 = s_fail; printf("  %s... ", #name); name(); if (s_fail == f0) { printf("PASS\n"); s_pass++; } } while(0)
#define ASSERT(cond) do { if(!(cond)) { printf("FAIL: %s:%d: %s\n", __FILE__, __LINE__, #cond); s_fail++; return; } } while(0)

TEST(test_chunked_body) {
    eb_http_response_t r;
    static const struct { const char *raw, *body; } cases[] = {
        {"HTTP/1.1 200 OK\r\nTransfer-Encoding: chunked\r\n\r\n4\r\nWiki\r\nA;x=1\r\npedia in \n\r\n0\r\n\r\n", "Wikipedia in \n"},
        {"HTTP/1.1 200 OK\r\ntransfer-encoding:gzip, Chunked\r\n\r\n5\r\nab\r\nc\r\n0\r\nT: x\r\n\r\n", "ab\r\nc"},
        {"HTTP/1.1 200 OK\r\nTransfer-Encoding: chunked\r\n\r\nFFFFFFFFFFFFFFFFFF\r\nabc", "abc"},
        {"HTTP/1.1 200 OK\r\nTransfer-Encoding: chunked\r\n\r\n", ""},
        {"HTTP/1.1 200 OK\r\nX: y\r\n\r\n4\r\nWiki\r\n0\r\n\r\n", "4\r\nWiki\r\n0\r\n\r\n"},
    };
    for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
        memset(&r, 0, sizeof(r));
        ASSERT(parse_response(cases[i].raw, strlen(cases[i].raw), &r) == 0);
        ASSERT(r.body_len == strlen(cases[i].body));
        ASSERT(strcmp(r.body, cases[i].body) == 0);
        eb_http_response_free(&r);
    }
}

int main(void) {
    printf("=== test_http_chunked ===\n");
    RUN(test_chunked_body);
    printf("\nResults: %d passed, %d failed\n", s_pass, s_fail);
    return s_fail > 0 ? 1 : 0;
}
