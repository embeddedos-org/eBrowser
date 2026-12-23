// SPDX-License-Identifier: MIT
#include "eBrowser/dns_security.h"
#include <stdio.h>
#include <string.h>

static int s_pass = 0, s_fail = 0;
#define TEST(name) static void name(void)
#define RUN(name) do { int f0 = s_fail; printf("  %s... ", #name); name(); if (s_fail == f0) { printf("PASS\n"); s_pass++; } } while(0)
#define ASSERT(cond) do { if(!(cond)) { printf("FAIL: %s:%d: %s\n", __FILE__, __LINE__, #cond); s_fail++; return; } } while(0)

TEST(test_insert_replaces) {
    static eb_dns_security_t d;
    eb_dns_init(&d);
    eb_dns_record_t r = {0}, out = {0};
    strcpy(r.name, "example.com");
    strcpy(r.addrs[0], "93.184.216.34");
    r.addr_count = 1;
    r.ttl = 300;
    eb_dns_cache_insert(&d, &r);
    strcpy(r.name, "Example.com");
    strcpy(r.addrs[0], "93.184.216.99");
    eb_dns_cache_insert(&d, &r);
    ASSERT(d.cache_count == 1);
    ASSERT(eb_dns_cache_lookup(&d, "example.com", EB_DNS_A, &out) == true);
    ASSERT(strcmp(out.addrs[0], "93.184.216.99") == 0);
}

int main(void) {
    printf("=== DNS Security Tests ===\n");
    RUN(test_insert_replaces);
    printf("\nResults: %d passed, %d failed\n", s_pass, s_fail);
    return s_fail > 0 ? 1 : 0;
}
