// SPDX-License-Identifier: MIT
#include "eBrowser/secure_storage.h"
#include <stdio.h>
#include <string.h>

static int s_pass = 0, s_fail = 0;
#define TEST(name) static void name(void)
#define RUN(name) do { int f0 = s_fail; printf("  %s... ", #name); name(); if (s_fail == f0) { printf("PASS\n"); s_pass++; } } while(0)
#define ASSERT(cond) do { if(!(cond)) { printf("FAIL: %s:%d: %s\n", __FILE__, __LINE__, #cond); s_fail++; return; } } while(0)

TEST(test_store_rejects_long_keys) {
    static eb_secure_store_t s;
    char key[EB_STORE_MAX_KEY + 10], out[16];
    memset(key, 'k', sizeof(key) - 1);
    key[sizeof(key) - 1] = '\0';
    ASSERT(eb_store_init(&s, NULL) == EB_STORE_OK);
    ASSERT(eb_store_open(&s, "pw") == EB_STORE_OK);
    ASSERT(eb_store_put_string(&s, key, "secret") == EB_STORE_ERR_INVALID);
    ASSERT(eb_store_count(&s) == 0);
    key[EB_STORE_MAX_KEY - 1] = '\0';
    ASSERT(eb_store_put_string(&s, key, "secret") == EB_STORE_OK);
    ASSERT(eb_store_get_string(&s, key, out, sizeof(out)) == EB_STORE_OK);
    ASSERT(strcmp(out, "secret") == 0);
}

int main(void) {
    printf("=== test_secure_storage_key ===\n");
    RUN(test_store_rejects_long_keys);
    printf("\nResults: %d passed, %d failed\n", s_pass, s_fail);
    return s_fail > 0 ? 1 : 0;
}
