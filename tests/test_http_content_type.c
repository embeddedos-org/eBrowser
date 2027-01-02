// SPDX-License-Identifier: MIT
#include "../src/network/http.c"
#include <stdio.h>
#include <string.h>

static int s_pass = 0, s_fail = 0;
#define TEST(name) static void name(void)
#define RUN(name) do { int f0 = s_fail; printf("  %s... ", #name); name(); if (s_fail == f0) { printf("PASS\n"); s_pass++; } } while(0)
#define ASSERT(cond) do { if(!(cond)) { printf("FAIL: %s:%d: %s\n", __FILE__, __LINE__, #cond); s_fail++; return; } } while(0)

TEST(test_content_type_lookup) {
    eb_http_response_t r;
    static const char *const typed[] = {
        "HTTP/1.1 200 OK\r\nCONTENT-TYPE:text/html\r\nX: y\r\n\r\nb",
        "HTTP/1.1 200 OK\r\nX: y\r\nContent-type:  text/html\r\n\r\nb",
        "HTTP/1.1 200 OK\r\nContent-Type: text/html\r\n\r\nContent-Type: text/plain\r\n",
    };
    for (int i = 0; i < 3; i++) {
        memset(&r, 0, sizeof(r));
        ASSERT(parse_response(typed[i], strlen(typed[i]), &r) == 0);
        ASSERT(r.content_type != NULL);
        ASSERT(strcmp(r.content_type, "text/html") == 0);
        eb_http_response_free(&r);
    }
    const char *untyped = "HTTP/1.1 200 OK\r\nX-Content-Type: a\r\n\r\nContent-Type: text/plain\r\n";
    memset(&r, 0, sizeof(r));
    ASSERT(parse_response(untyped, strlen(untyped), &r) == 0);
    ASSERT(r.content_type == NULL);
    eb_http_response_free(&r);
}

int main(void) {
    printf("=== test_http_content_type ===\n");
    RUN(test_content_type_lookup);
    printf("\nResults: %d passed, %d failed\n", s_pass, s_fail);
    return s_fail > 0 ? 1 : 0;
}
