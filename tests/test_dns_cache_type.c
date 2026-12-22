// SPDX-License-Identifier: MIT
#include "eBrowser/dns_security.h"
#include <stdio.h>
#include <string.h>

static int s_pass = 0, s_fail = 0;
#define TEST(name) static void name(void)
#define RUN(name) do { int f0 = s_fail; printf("  %s... ", #name); name(); if (s_fail == f0) { printf("PASS\n"); s_pass++; } } while(0)
#define ASSERT(cond) do { if(!(cond)) { printf("FAIL: %s:%d: %s\n", __FILE__, __LINE__, #cond); s_fail++; return; } } while(0)

TEST(test_cache_separates_types) {
    static eb_dns_security_t d;
    eb_dns_record_t r;
    eb_dns_init(&d);
    ASSERT(eb_dns_resolve(&d, "a.test", EB_DNS_A, &r) == 0);
    ASSERT(eb_dns_cache_lookup(&d, "a.test", EB_DNS_A, &r));
    ASSERT(!eb_dns_cache_lookup(&d, "a.test", EB_DNS_AAAA, &r));
    ASSERT(eb_dns_resolve(&d, "a.test", EB_DNS_AAAA, &r) == 0);
    ASSERT(d.cache_count == 2);
    /* A record inserted without a type is found for every type, as before. */
    memset(&r, 0, sizeof(r));
    strcpy(r.name, "b.test"); r.ttl = 60;
    eb_dns_cache_insert(&d, &r);
    ASSERT(eb_dns_cache_lookup(&d, "b.test", EB_DNS_AAAA, &r));
    eb_dns_destroy(&d);
}

int main(void) {
    printf("=== test_dns_cache_type ===\n");
    RUN(test_cache_separates_types);
    printf("\nResults: %d passed, %d failed\n", s_pass, s_fail);
    return s_fail > 0 ? 1 : 0;
}
