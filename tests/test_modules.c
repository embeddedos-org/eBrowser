// SPDX-License-Identifier: MIT
#include "eBrowser/js_engine.h"
#include "eBrowser/cache.h"
#include "eBrowser/cookies.h"
#include "eBrowser/logger.h"
#include "eBrowser/metrics.h"
#include "eBrowser/plugin.h"
#include "eBrowser/permissions.h"
#include <stdio.h>
#include <string.h>

static int s_pass = 0, s_fail = 0;
#define TEST(name) static void name(void)
#define RUN(name) do { printf("  %s... ", #name); name(); printf("PASS\n"); s_pass++; } while(0)
#define ASSERT(cond) do { if(!(cond)) { printf("FAIL: %s:%d: %s\n", __FILE__, __LINE__, #cond); s_fail++; return; } } while(0)

TEST(test_js_init) {
    eb_js_ctx_t ctx;
    ASSERT(eb_js_init(&ctx, NULL));
    ASSERT(ctx.initialized);
    ASSERT(ctx.config.memory_limit == 4 * 1024 * 1024);
    eb_js_deinit(&ctx);
    ASSERT(!ctx.initialized);
}

TEST(test_js_console_log) {
    eb_js_ctx_t ctx;
    eb_js_init(&ctx, NULL);
    eb_js_console_log(&ctx, "hello");
    ASSERT(strstr(eb_js_get_console_output(&ctx), "hello") != NULL);
    eb_js_deinit(&ctx);
}

TEST(test_js_eval_console) {
    eb_js_ctx_t ctx;
    eb_js_init(&ctx, NULL);
    const char *script = "console.log(\"world\")";
    eb_js_eval(&ctx, script, strlen(script));
    ASSERT(strstr(eb_js_get_console_output(&ctx), "world") != NULL);
    eb_js_deinit(&ctx);
}

TEST(test_cookie_identity_includes_the_path) {
    static eb_cookie_jar_t jar;
    eb_cookie_jar_init(&jar);
    ASSERT(eb_cookie_jar_parse_set_cookie(&jar, "id=root; Path=/", "example.com"));
    ASSERT(eb_cookie_jar_parse_set_cookie(&jar, "id=app; Path=/app", "example.com"));
    ASSERT(eb_cookie_jar_count(&jar) == 2);
    ASSERT(eb_cookie_jar_parse_set_cookie(&jar, "id=app2; Path=/app", "example.com"));
    ASSERT(eb_cookie_jar_count(&jar) == 2);
    ASSERT(strcmp(jar.cookies[0].value, "root") == 0);
    ASSERT(strcmp(jar.cookies[1].value, "app2") == 0);
    /* Neither an empty path nor one without a slash is a path of its own */
    ASSERT(eb_cookie_jar_parse_set_cookie(&jar, "id=root2; Path=", "example.com"));
    ASSERT(eb_cookie_jar_parse_set_cookie(&jar, "id=root3; Path=app", "example.com"));
    ASSERT(eb_cookie_jar_parse_set_cookie(&jar, "id=app3; Path= /app ; Secure", "example.com"));
    ASSERT(eb_cookie_jar_count(&jar) == 2);
    ASSERT(strcmp(jar.cookies[0].value, "root3") == 0);
    ASSERT(strcmp(jar.cookies[1].value, "app3") == 0 && jar.cookies[1].secure);
    /* A path that is too long is cut off */
    static char longest[EB_COOKIE_MAX_PATH * 2];
    memset(longest, 'x', sizeof(longest) - 1);
    memcpy(longest, "id=l; Path=/", 12);
    ASSERT(eb_cookie_jar_parse_set_cookie(&jar, longest, "example.net"));
    ASSERT(strlen(jar.cookies[2].path) == EB_COOKIE_MAX_PATH - 1);
    /* Without a path, all of them are meant */
    ASSERT(eb_cookie_jar_parse_set_cookie(&jar, "id=other", "example.org"));
    ASSERT(eb_cookie_jar_remove(&jar, "id", "example.com"));
    ASSERT(eb_cookie_jar_count(&jar) == 2);
    ASSERT(!eb_cookie_jar_remove(&jar, "id", "example.com"));
}

TEST(test_cookies_are_sent_only_below_their_path) {
    static const struct { const char *path, *url; int sent; } cases[] = {
        {"/app", "https://example.com/app", 1},        {"/app", "https://example.com/app/x?y=1", 1},
        {"/app", "https://example.com/app?x", 1},      {"/app", "https://example.com/app#x", 1},
        {"/app", "https://example.com/page", 0},       {"/app", "https://example.com/apple", 0},
        {"/app", "https://example.com", 0},            {"/app", "https://example.com?u=/app", 0},
        {"/app", "https://example.com/page?u=/app", 0}, {"/app", "https://example.com/App", 0},
        {"/app/", "https://example.com/app/x", 1},     {"/app/", "https://example.com/app", 0},
        {"/", "https://example.com", 1},               {"/", "https://example.com/page", 1},
        {"", "https://example.com/page", 1},           {"app", "https://example.com/page", 1},
        {"/app ; Secure", "https://example.com/app", 1}, {"  /app\t", "https://example.com/app", 1},
        {" /app ", "https://example.com/page", 0},     {" ; Secure", "https://example.com/page", 1},
    };
    for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
        static eb_cookie_jar_t jar;
        char header[64], out[64];
        eb_cookie_jar_init(&jar);
        snprintf(header, sizeof(header), "id=1; Path=%s", cases[i].path);
        ASSERT(eb_cookie_jar_parse_set_cookie(&jar, header, "example.com"));
        ASSERT(eb_cookie_jar_get_for_url(&jar, cases[i].url, true, out, sizeof(out)) == cases[i].sent);
    }
}

TEST(test_cookies_rejected_header_and_full_jar) {
    static eb_cookie_jar_t jar;
    char header[64];
    eb_cookie_jar_init(&jar);
    for (int i = 0; i < EB_COOKIE_JAR_SIZE; i++) {
        snprintf(header, sizeof(header), "id=%d; Path=/%d", i, i);
        ASSERT(eb_cookie_jar_parse_set_cookie(&jar, header, "example.com"));
    }
    ASSERT(!eb_cookie_jar_parse_set_cookie(&jar, "no name and value", "example.com"));
    ASSERT(!eb_cookie_jar_parse_set_cookie(&jar, "id=more; Path=/more", "example.com"));
    ASSERT(eb_cookie_jar_parse_set_cookie(&jar, "id=new; Path=/5", "example.com"));
    ASSERT(eb_cookie_jar_count(&jar) == EB_COOKIE_JAR_SIZE);
    for (int i = 0; i < EB_COOKIE_JAR_SIZE; i++) {
        snprintf(header, sizeof(header), "%d", i);
        ASSERT(strcmp(jar.cookies[i].value, i == 5 ? "new" : header) == 0);
    }
}

TEST(test_js_timers) {
    eb_js_ctx_t ctx;
    eb_js_init(&ctx, NULL);
    int id1 = eb_js_set_timeout(&ctx, "console.log(\"t1\")", 100);
    ASSERT(id1 > 0);
    int id2 = eb_js_set_interval(&ctx, "console.log(\"t2\")", 200);
    ASSERT(id2 > 0);
    ASSERT(eb_js_clear_timer(&ctx, id1));
    ASSERT(!eb_js_clear_timer(&ctx, 999));
    eb_js_deinit(&ctx);
}

TEST(test_cookie_jar_reuses_removed_slots) {
    static eb_cookie_jar_t jar;
    char hdr[64];
    eb_cookie_jar_init(&jar);
    for (int i = 0; i < EB_COOKIE_JAR_SIZE; i++) {
        snprintf(hdr, sizeof(hdr), "c%d=1", i);
        ASSERT(eb_cookie_jar_parse_set_cookie(&jar, hdr, "example.com"));
    }
    ASSERT(!eb_cookie_jar_parse_set_cookie(&jar, "extra=1", "example.com"));
    ASSERT(eb_cookie_jar_remove(&jar, "c5", "example.com"));
    ASSERT(eb_cookie_jar_parse_set_cookie(&jar, "extra=1", "example.com"));
    ASSERT(eb_cookie_jar_count(&jar) == EB_COOKIE_JAR_SIZE);
}

TEST(test_cache_basic) {
    static eb_cache_t cache;
    eb_cache_init(&cache, 1024 * 1024);
    const uint8_t data[] = "hello cache";
    ASSERT(eb_cache_put(&cache, "http://example.com", data, sizeof(data), "etag1", 3600));
    eb_cache_entry_t *e = eb_cache_get(&cache, "http://example.com");
    ASSERT(e != NULL);
    ASSERT(e->data_len == sizeof(data));
    ASSERT(memcmp(e->data, data, sizeof(data)) == 0);
    ASSERT(eb_cache_get(&cache, "http://missing.com") == NULL);
    eb_cache_invalidate(&cache, "http://example.com");
    ASSERT(eb_cache_get(&cache, "http://example.com") == NULL);
    eb_cache_clear(&cache);
}

TEST(test_cache_reuses_freed_slots) {
    /* Fill every slot, then drop every entry: the cache is empty again, so a
     * new URL must be cached. Before the fix the freed slots were never
     * reused and every later put of a new URL returned false. */
    static eb_cache_t cache;
    char url[64];
    const uint8_t data[] = "x";
    eb_cache_init(&cache, 1024 * 1024);
    for (int i = 0; i < EB_CACHE_MAX_ENTRIES; i++) {
        snprintf(url, sizeof(url), "http://example.com/%d", i);
        ASSERT(eb_cache_put(&cache, url, data, sizeof(data), NULL, 0));
    }
    for (int i = 0; i < EB_CACHE_MAX_ENTRIES; i++) {
        snprintf(url, sizeof(url), "http://example.com/%d", i);
        ASSERT(eb_cache_invalidate(&cache, url));
    }
    ASSERT(eb_cache_size(&cache) == 0);
    ASSERT(eb_cache_put(&cache, "http://example.org/new", data, sizeof(data), NULL, 0));
    ASSERT(eb_cache_get(&cache, "http://example.org/new") != NULL);

    /* A full cache makes room for a new URL by evicting the least recently
     * used entry, and the new entry takes that slot. */
    eb_cache_clear(&cache);
    for (int i = 0; i < EB_CACHE_MAX_ENTRIES; i++) {
        snprintf(url, sizeof(url), "http://example.com/%d", i);
        ASSERT(eb_cache_put(&cache, url, data, sizeof(data), "old-etag", 0));
    }
    ASSERT(eb_cache_put(&cache, "http://example.org/next", data, sizeof(data), NULL, 0));
    eb_cache_entry_t *e = eb_cache_get(&cache, "http://example.org/next");
    ASSERT(e != NULL);
    ASSERT(e->etag[0] == '\0');
    ASSERT(eb_cache_size(&cache) == (size_t)EB_CACHE_MAX_ENTRIES * sizeof(data));
    eb_cache_clear(&cache);
}

TEST(test_cookies_basic) {
    eb_cookie_jar_t jar;
    eb_cookie_jar_init(&jar);
    ASSERT(eb_cookie_jar_parse_set_cookie(&jar, "name=value; Path=/; Secure; HttpOnly", "example.com"));
    ASSERT(eb_cookie_jar_count(&jar) == 1);
    char buf[512];
    int n = eb_cookie_jar_get_for_url(&jar, "https://example.com/page", true, buf, sizeof(buf));
    ASSERT(n == 1);
    ASSERT(strstr(buf, "name=value") != NULL);
    n = eb_cookie_jar_get_for_url(&jar, "http://example.com/page", false, buf, sizeof(buf));
    ASSERT(n == 0);
    eb_cookie_jar_remove(&jar, "name", "example.com");
    ASSERT(eb_cookie_jar_count(&jar) == 0);
    eb_cookie_jar_clear(&jar);
}

TEST(test_cookies_set) {
    eb_cookie_jar_t jar;
    eb_cookie_jar_init(&jar);
    ASSERT(eb_cookie_jar_set(&jar, "session", "abc123", "test.com", "/api", 3600));
    ASSERT(eb_cookie_jar_count(&jar) == 1);
    eb_cookie_jar_clear(&jar);
}

static int s_log_count = 0;
static void test_log_cb(eb_log_level_t level, const char *module, const char *msg) {
    (void)level; (void)module; (void)msg; s_log_count++;
}

TEST(test_logger) {
    eb_log_init();
    ASSERT(eb_log_get_level() == EB_LOG_INFO);
    eb_log_set_level(EB_LOG_DEBUG);
    ASSERT(eb_log_get_level() == EB_LOG_DEBUG);
    ASSERT(strcmp(eb_log_level_name(EB_LOG_ERROR), "ERROR") == 0);
    s_log_count = 0;
    eb_log_set_callback(test_log_cb);
    eb_log_write(EB_LOG_INFO, "TEST", "hello %d", 42);
    ASSERT(s_log_count == 1);
    eb_log_write(EB_LOG_TRACE, "TEST", "filtered");
    ASSERT(s_log_count == 1);
    eb_log_set_callback(NULL);
}

TEST(test_metrics) {
    eb_metrics_t m;
    eb_metrics_init(&m);
    ASSERT(m.parse_time_us == 0);
    eb_metrics_record_parse(&m, 100);
    eb_metrics_record_layout(&m, 200);
    eb_metrics_record_render(&m, 300);
    eb_metrics_tick_frame(&m);
    ASSERT(m.parse_time_us == 100);
    ASSERT(m.layout_time_us == 200);
    ASSERT(m.render_time_us == 300);
    ASSERT(m.frame_count == 1);
    eb_metrics_reset(&m);
    ASSERT(m.frame_count == 0);
}

static bool test_plugin_init_called = false;
static bool test_plugin_init_fn(void *ud) { (void)ud; test_plugin_init_called = true; return true; }
static bool test_plugin_hook_fn(eb_plugin_hook_t hook, const eb_plugin_event_t *ev, void *ud) { (void)hook; (void)ev; (void)ud; return true; }

TEST(test_plugin_system) {
    eb_plugin_manager_t mgr;
    eb_plugin_manager_init(&mgr);
    eb_plugin_t p;
    memset(&p, 0, sizeof(p));
    strncpy(p.name, "test_plugin", EB_PLUGIN_MAX_NAME - 1);
    strncpy(p.version, "1.0", 15);
    p.priority = 10;
    p.init = test_plugin_init_fn;
    p.on_event = test_plugin_hook_fn;
    p.hooks[EB_HOOK_ON_PAGE_LOAD] = true;
    test_plugin_init_called = false;
    ASSERT(eb_plugin_register(&mgr, &p));
    ASSERT(test_plugin_init_called);
    ASSERT(mgr.count == 1);
    ASSERT(!eb_plugin_register(&mgr, &p));
    ASSERT(eb_plugin_find(&mgr, "test_plugin") != NULL);
    ASSERT(eb_plugin_find(&mgr, "nonexistent") == NULL);
    eb_plugin_event_t ev;
    memset(&ev, 0, sizeof(ev));
    ev.url = "http://test.com";
    ASSERT(eb_plugin_dispatch(&mgr, EB_HOOK_ON_PAGE_LOAD, &ev) == 1);
    ASSERT(eb_plugin_dispatch(&mgr, EB_HOOK_ON_RENDER, &ev) == 0);
    ASSERT(eb_plugin_disable(&mgr, "test_plugin"));
    ASSERT(eb_plugin_dispatch(&mgr, EB_HOOK_ON_PAGE_LOAD, &ev) == 0);
    ASSERT(eb_plugin_enable(&mgr, "test_plugin"));
    ASSERT(eb_plugin_unregister(&mgr, "test_plugin"));
    ASSERT(mgr.count == 0);
    eb_plugin_manager_shutdown(&mgr);
}

TEST(test_permissions) {
    eb_permission_ctx_t ctx;
    eb_permissions_init(&ctx, "https://example.com");
    ASSERT(eb_permissions_query(&ctx, EB_PERM_STORAGE) == EB_PERM_STATE_GRANTED);
    ASSERT(eb_permissions_query(&ctx, EB_PERM_CAMERA) == EB_PERM_STATE_DENIED);
    ASSERT(!eb_permissions_request(&ctx, EB_PERM_CAMERA));
    ASSERT(strcmp(eb_permission_name(EB_PERM_CAMERA), "camera") == 0);
    ASSERT(strcmp(eb_permission_name(EB_PERM_GEOLOCATION), "geolocation") == 0);
    eb_permissions_revoke(&ctx, EB_PERM_STORAGE);
    ASSERT(eb_permissions_query(&ctx, EB_PERM_STORAGE) == EB_PERM_STATE_DENIED);
}

int main(void) {
    printf("=== Phase 2-7 Module Tests ===\n");
    RUN(test_js_init);
    RUN(test_js_console_log);
    RUN(test_js_eval_console);
    RUN(test_cookie_identity_includes_the_path);
    RUN(test_cookies_are_sent_only_below_their_path);
    RUN(test_cookies_rejected_header_and_full_jar);
    RUN(test_js_timers);
    RUN(test_cookie_jar_reuses_removed_slots);
    RUN(test_cache_basic);
    RUN(test_cache_reuses_freed_slots);
    RUN(test_cookies_basic);
    RUN(test_cookies_set);
    RUN(test_logger);
    RUN(test_metrics);
    RUN(test_plugin_system);
    RUN(test_permissions);
    printf("\nResults: %d passed, %d failed\n", s_pass, s_fail);
    return s_fail > 0 ? 1 : 0;
}
