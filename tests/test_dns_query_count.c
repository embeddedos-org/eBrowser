// SPDX-License-Identifier: MIT
#include "eBrowser/dns_security.h"
#include <stdio.h>
#include <string.h>

static int s_pass = 0, s_fail = 0;
#define TEST(name) static void name(void)
#define RUN(name) do { int f0 = s_fail; printf("  %s... ", #name); name(); if (s_fail == f0) { printf("PASS\n"); s_pass++; } } while(0)
#define ASSERT(cond) do { if(!(cond)) { printf("FAIL: %s:%d: %s\n", __FILE__, __LINE__, #cond); s_fail++; return; } } while(0)

TEST(test_doh_counts_once) {
    static eb_dns_security_t d;
    eb_dns_init(&d);
    eb_dns_record_t r;
    ASSERT(eb_dns_resolve_doh(&d, "example.com", EB_DNS_A, &r) == 0);
    ASSERT(d.queries == 1);
    ASSERT(d.cache_misses == 1);
    ASSERT(eb_dns_resolve_doh(&d, "example.com", EB_DNS_A, &r) == 0);
    ASSERT(d.queries == 1);
    ASSERT(d.cache_hits == 1);
}

int main(void) {
    printf("=== DNS Security Tests ===\n");
    RUN(test_doh_counts_once);
    printf("\nResults: %d passed, %d failed\n", s_pass, s_fail);
    return s_fail > 0 ? 1 : 0;
}
