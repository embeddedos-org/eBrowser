// SPDX-License-Identifier: MIT
/* Unit tests for the LRU cache in src/perf/perf.c.
 *
 * eb_perf had no ctest target at all, so none of this code was covered: the
 * three executables that link it (benchmark, http2_server, load_test_combined)
 * are build targets, not registered tests. The first two cases below are
 * regressions — both crashed or hung before the guards in eb_cache_put() and
 * eb_cache_get() were repaired. */
#include "eBrowser/perf.h"
#include <stdio.h>
#include <string.h>

static int s_pass = 0, s_fail = 0;
#define TEST(name) static void name(void)
#define RUN(name) do { \
    int failures_before = s_fail; \
    printf("  %s... ", #name); \
    name(); \
    if (s_fail == failures_before) { printf("PASS\n"); s_pass++; } \
} while(0)
#define ASSERT(cond) do { if(!(cond)) { printf("FAIL: %s:%d: %s\n", __FILE__, __LINE__, #cond); s_fail++; return; } } while(0)

/* Regression: the guard that rejects a NULL cache dereferenced it first. */
TEST(test_get_null_cache_does_not_crash) {
    ASSERT(eb_cache_get(NULL, "k", NULL) == NULL);
}

TEST(test_get_null_key_counts_a_miss) {
    eb_lru_cache_t c;
    eb_cache_init(&c, 8, 4096);
    ASSERT(eb_cache_get(&c, NULL, NULL) == NULL);
    ASSERT(c.misses == 1);
    eb_cache_destroy(&c);
}

/* Regression: a value that cannot ever fit the byte budget made the eviction
 * loop spin against an already-empty cache. */
TEST(test_put_larger_than_byte_budget_is_refused) {
    eb_lru_cache_t c;
    eb_cache_init(&c, 8, 64);
    char big[256];
    memset(big, 'x', sizeof(big));
    ASSERT(eb_cache_put(&c, "keep", "existing", 9, 0) == true);
    ASSERT(eb_cache_put(&c, "big", big, sizeof(big), 0) == false);
    ASSERT(c.count == 1);
    ASSERT(c.current_bytes == 9);
    ASSERT(eb_cache_get(&c, "keep", NULL) != NULL);
    eb_cache_destroy(&c);
}

/* Regression: max_entries == 0 makes `count >= max_entries` true forever. */
TEST(test_put_into_zero_entry_cache_is_refused) {
    eb_lru_cache_t c;
    eb_cache_init(&c, 1, 0);
    ASSERT(eb_cache_put(&c, "keep", "v", 1, 0) == true);
    c.max_entries = 0;
    ASSERT(eb_cache_put(&c, "k", "v", 1, 0) == false);
    ASSERT(c.count == 1);
    ASSERT(eb_cache_get(&c, "keep", NULL) != NULL);
    eb_cache_destroy(&c);
}

TEST(test_put_get_remove_roundtrip) {
    eb_lru_cache_t c;
    eb_cache_init(&c, 4, 4096);
    ASSERT(eb_cache_put(&c, "a", "alpha", 6, 0) == true);
    size_t sz = 0;
    void *v = eb_cache_get(&c, "a", &sz);
    ASSERT(v != NULL);
    ASSERT(sz == 6);
    ASSERT(strcmp((const char *)v, "alpha") == 0);
    ASSERT(c.hits == 1);
    ASSERT(eb_cache_get(&c, "missing", NULL) == NULL);
    ASSERT(c.misses == 1);
    ASSERT(eb_cache_remove(&c, "a") == true);
    ASSERT(eb_cache_get(&c, "a", NULL) == NULL);
    eb_cache_destroy(&c);
}

/* A put that fits the budget still evicts to make room for itself. */
TEST(test_put_evicts_to_make_room) {
    eb_lru_cache_t c;
    eb_cache_init(&c, 8, 16);
    ASSERT(eb_cache_put(&c, "a", "0123456789", 10, 0) == true);
    ASSERT(c.count == 1);
    ASSERT(eb_cache_put(&c, "b", "0123456789", 10, 0) == true);
    ASSERT(c.count == 1);
    ASSERT(eb_cache_get(&c, "b", NULL) != NULL);
    eb_cache_destroy(&c);
}

/* Regression: eb_cache_remove() closes the gap in entries[] by moving the
 * later nodes down one slot, but the LRU list still pointed at their old
 * addresses. After the first eviction the list no longer matched the array,
 * so later evictions dropped the wrong entry and puts could be refused. */
TEST(test_eviction_order_survives_earlier_evictions) {
    eb_lru_cache_t c;
    eb_cache_init(&c, 3, 0);
    ASSERT(eb_cache_put(&c, "a", "1", 2, 0));
    ASSERT(eb_cache_put(&c, "b", "2", 2, 0));
    ASSERT(eb_cache_put(&c, "c", "3", 2, 0));
    ASSERT(eb_cache_get(&c, "a", NULL) != NULL);   /* LRU order now b, c, a */
    ASSERT(eb_cache_put(&c, "d", "4", 2, 0));      /* evicts b */
    ASSERT(eb_cache_get(&c, "b", NULL) == NULL);
    ASSERT(eb_cache_put(&c, "e", "5", 2, 0));      /* evicts c */
    ASSERT(eb_cache_get(&c, "c", NULL) == NULL);
    ASSERT(eb_cache_put(&c, "f", "6", 2, 0));      /* evicts a */
    ASSERT(eb_cache_get(&c, "a", NULL) == NULL);
    ASSERT(c.count == 3);
    ASSERT(eb_cache_get(&c, "d", NULL) != NULL);
    ASSERT(eb_cache_get(&c, "e", NULL) != NULL);
    ASSERT(eb_cache_get(&c, "f", NULL) != NULL);
    eb_cache_destroy(&c);
}

/* Removing from the middle must leave a list that walks every entry once,
 * head to tail, in most-recently-used order. */
TEST(test_remove_keeps_list_consistent) {
    eb_lru_cache_t c;
    eb_cache_init(&c, 8, 0);
    const char *keys[] = { "k0", "k1", "k2", "k3", "k4" };
    for (int i = 0; i < 5; i++) ASSERT(eb_cache_put(&c, keys[i], "v", 2, 0));
    ASSERT(eb_cache_remove(&c, "k1"));
    ASSERT(eb_cache_remove(&c, "k3"));
    const char *want[] = { "k4", "k2", "k0" };
    int n = 0;
    for (eb_lru_node_t *it = c.head; it && n < 8; it = it->next, n++) {
        ASSERT(n < 3);
        ASSERT(it >= c.entries && it < c.entries + c.count);
        ASSERT(strcmp(it->key, want[n]) == 0);
    }
    ASSERT(n == 3);
    ASSERT(c.tail != NULL && strcmp(c.tail->key, "k0") == 0);
    eb_cache_destroy(&c);
}

/* Random put/get/remove sequences, checked against a plain array kept in
 * most-recently-used order. Many seeds, so the result does not hang on one
 * lucky ordering. */
static unsigned s_rng;
static unsigned rnd(void) { s_rng = s_rng * 1103515245u + 12345u; return (s_rng >> 16) & 0x7fff; }

TEST(test_random_sequences_match_reference_lru) {
    enum { CAP = 5, KEYS = 9, OPS = 400, SEEDS = 200 };
    static eb_lru_cache_t c;
    for (unsigned seed = 1; seed <= SEEDS; seed++) {
        s_rng = seed;
        int model[CAP]; int mn = 0;   /* model[0] is most recently used */
        eb_cache_init(&c, CAP, 0);
        for (int op = 0; op < OPS; op++) {
            int k = (int)(rnd() % KEYS);
            char key[8]; snprintf(key, sizeof(key), "k%d", k);
            int at = -1;
            for (int i = 0; i < mn; i++) if (model[i] == k) at = i;
            unsigned what = rnd() % 3;
            if (what == 0) {                       /* put */
                ASSERT(eb_cache_put(&c, key, "v", 2, 0));
                if (at >= 0) { for (int i = at; i > 0; i--) model[i] = model[i-1]; }
                else { if (mn == CAP) mn--; for (int i = mn; i > 0; i--) model[i] = model[i-1]; mn++; }
                model[0] = k;
            } else if (what == 1) {                /* get */
                void *v = eb_cache_get(&c, key, NULL);
                ASSERT((v != NULL) == (at >= 0));
                if (at >= 0) { for (int i = at; i > 0; i--) model[i] = model[i-1]; model[0] = k; }
            } else {                               /* remove */
                ASSERT(eb_cache_remove(&c, key) == (at >= 0));
                if (at >= 0) { for (int i = at; i < mn - 1; i++) model[i] = model[i+1]; mn--; }
            }
            ASSERT(c.count == mn);
            int n = 0;
            for (eb_lru_node_t *it = c.head; it && n <= CAP; it = it->next, n++) {
                char want[8]; snprintf(want, sizeof(want), "k%d", model[n < mn ? n : 0]);
                ASSERT(n < mn);
                ASSERT(strcmp(it->key, want) == 0);
            }
            ASSERT(n == mn);
        }
        eb_cache_destroy(&c);
    }
}

/* Regression: putting a new value under a key that is already cached kept
 * the old entry's creation time, so the new value's TTL was counted from the
 * first put. A value refreshed with a 10 s TTL after the old one had been
 * cached for 20 s was treated as expired on the next get and dropped. */
TEST(test_put_update_restarts_ttl) {
    eb_lru_cache_t c;
    eb_cache_init(&c, 4, 4096);
    ASSERT(eb_cache_put(&c, "k", "old", 4, 10) == true);
    ASSERT(c.count == 1);
    ASSERT(c.entries[0].created >= 20u * 1000000u);
    c.entries[0].created -= 20u * 1000000u;   /* the old value is 20 s old */
    ASSERT(eb_cache_put(&c, "k", "new", 4, 10) == true);
    size_t sz = 0;
    void *v = eb_cache_get(&c, "k", &sz);
    ASSERT(v != NULL);
    ASSERT(sz == 4);
    ASSERT(strcmp((const char *)v, "new") == 0);
    ASSERT(c.count == 1);
    ASSERT(c.misses == 0);
    eb_cache_destroy(&c);
}

/* The old entry's age must not leak into the new value however the TTLs of
 * the two puts compare. */
TEST(test_put_update_ttl_many_ages) {
    static const uint32_t ttls[] = { 1, 2, 5, 30 };
    for (size_t t = 0; t < sizeof(ttls) / sizeof(ttls[0]); t++) {
        for (uint32_t age = 0; age <= 2 * ttls[t] + 2; age++) {
            eb_lru_cache_t c;
            eb_cache_init(&c, 4, 4096);
            ASSERT(eb_cache_put(&c, "a", "1", 2, ttls[t]));
            ASSERT(eb_cache_put(&c, "k", "old", 4, ttls[t]));
            uint64_t back = (uint64_t)age * 1000000u;
            if (c.entries[0].created < back || c.entries[1].created < back) {
                eb_cache_destroy(&c);   /* clock too close to its epoch to age */
                continue;
            }
            for (int i = 0; i < c.count; i++) c.entries[i].created -= back;
            ASSERT(eb_cache_put(&c, "k", "new", 4, ttls[t]));
            void *v = eb_cache_get(&c, "k", NULL);
            ASSERT(v != NULL);
            ASSERT(strcmp((const char *)v, "new") == 0);
            /* "a" was not touched, so its own age still applies. */
            ASSERT((eb_cache_get(&c, "a", NULL) != NULL) == (age <= ttls[t]));
            eb_cache_destroy(&c);
        }
    }
}

int main(void) {
    printf("=== Performance LRU Cache Tests ===\n");
    RUN(test_get_null_cache_does_not_crash);
    RUN(test_get_null_key_counts_a_miss);
    RUN(test_put_larger_than_byte_budget_is_refused);
    RUN(test_put_into_zero_entry_cache_is_refused);
    RUN(test_put_get_remove_roundtrip);
    RUN(test_put_evicts_to_make_room);
    RUN(test_eviction_order_survives_earlier_evictions);
    RUN(test_remove_keeps_list_consistent);
    RUN(test_random_sequences_match_reference_lru);
    RUN(test_put_update_restarts_ttl);
    RUN(test_put_update_ttl_many_ages);
    printf("\nResults: %d passed, %d failed\n", s_pass, s_fail);
    return s_fail > 0 ? 1 : 0;
}
