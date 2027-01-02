// SPDX-License-Identifier: MIT
// Settings saved by one run of the browser are read by the next. Each
// eb_settings_deinit() and eb_settings_init() pair stands for a restart.
#include "eBrowser/settings_page.h"
#include "eBrowser/secure_storage.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int s_pass = 0, s_fail = 0, s_cur_fail = 0;
#define TEST(name) static void name(void)
#define RUN(name) do { printf("  %s... ", #name); s_cur_fail = 0; name(); \
    eb_settings_deinit(); \
    if (s_cur_fail) s_fail++; else { printf("PASS\n"); s_pass++; } } while(0)
#define ASSERT(cond) do { if(!(cond)) { printf("FAIL: %s:%d: %s\n", __FILE__, __LINE__, #cond); s_cur_fail = 1; return; } } while(0)

#define SETTINGS_FILE SETTINGS_HOME "/.config/eBrowser/settings.kv"

static bool restart(void) {
    eb_settings_deinit();
    return eb_settings_init();
}

/* Like a first start: no settings file yet. */
static bool first_start(void) {
    remove(SETTINGS_FILE);
    return eb_settings_init();
}

TEST(test_first_start_has_no_settings) {
    char value[64];
    ASSERT(first_start());
    ASSERT(!eb_settings_get_string("startup.url", value, sizeof(value)));
    ASSERT(eb_settings_get_bool("privacy.dnt", true));
}

TEST(test_settings_are_read_after_a_restart) {
    char value[64];
    ASSERT(first_start());
    ASSERT(eb_settings_set_string("startup.url", "https://example.com"));
    ASSERT(eb_settings_set_bool("privacy.dnt", false));
    ASSERT(restart());
    ASSERT(eb_settings_get_string("startup.url", value, sizeof(value)));
    ASSERT(strcmp(value, "https://example.com") == 0);
    ASSERT(!eb_settings_get_bool("privacy.dnt", true));
}

TEST(test_settings_can_be_changed_after_a_restart) {
    char value[64];
    ASSERT(first_start());
    ASSERT(eb_settings_set_string("appearance.theme", "dark"));
    ASSERT(eb_settings_set_string("startup.url", "https://example.com"));
    ASSERT(restart());
    ASSERT(eb_settings_set_string("appearance.theme", "light"));
    ASSERT(restart());
    ASSERT(eb_settings_get_string("appearance.theme", value, sizeof(value)));
    ASSERT(strcmp(value, "light") == 0);
    ASSERT(eb_settings_get_string("startup.url", value, sizeof(value)));
    ASSERT(strcmp(value, "https://example.com") == 0);
}

/* A file whose number of entries cannot be true is ignored, not used. */
TEST(test_damaged_file_is_ignored) {
    const int counts[] = { -1, EB_STORE_MAX_ENTRIES + 1 };
    for (size_t i = 0; i < sizeof(counts) / sizeof(counts[0]); i++) {
        const uint32_t magic = EB_STORE_MAGIC;
        const uint8_t salt[16] = {0};
        char value[64];
        FILE *f = fopen(SETTINGS_FILE, "wb");
        ASSERT(f);
        fwrite(&magic, sizeof(magic), 1, f);
        fwrite(salt, sizeof(salt), 1, f);
        fwrite(&counts[i], sizeof(counts[i]), 1, f);
        fclose(f);
        ASSERT(eb_settings_init());
        ASSERT(!eb_settings_get_string("startup.url", value, sizeof(value)));
        ASSERT(eb_settings_set_string("startup.url", "https://example.com"));
        ASSERT(restart());
        ASSERT(eb_settings_get_string("startup.url", value, sizeof(value)));
        ASSERT(strcmp(value, "https://example.com") == 0);
        eb_settings_deinit();
    }
}

/* An entry longer than the store can hold is dropped with all that follow. The
 * entry before it is kept. */
TEST(test_damaged_entry_is_ignored) {
    static eb_secure_store_t store;
    char value[64];
    ASSERT(first_start());
    ASSERT(eb_settings_set_string("startup.url", "https://example.com"));
    eb_settings_deinit();
    ASSERT(eb_store_init(&store, SETTINGS_FILE) == EB_STORE_OK);
    ASSERT(eb_store_load(&store) == EB_STORE_OK);
    store.entries[1] = store.entries[0];
    strcpy(store.entries[1].key, "appearance.theme");
    store.entries[1].encrypted_len = (size_t)1 << 30;
    store.entry_count = 2;
    ASSERT(eb_store_save(&store) == EB_STORE_OK);
    ASSERT(eb_settings_init());
    ASSERT(!eb_settings_get_string("appearance.theme", value, sizeof(value)));
    ASSERT(eb_settings_get_string("startup.url", value, sizeof(value)));
    ASSERT(strcmp(value, "https://example.com") == 0);
}

/* What a dropped entry held must not get into the setting saved in its place. */
TEST(test_setting_saved_over_a_damaged_entry_is_kept) {
    static eb_secure_store_t store;
    char value[64];
    ASSERT(eb_store_init(&store, SETTINGS_FILE) == EB_STORE_OK);
    ASSERT(eb_store_open(&store, "any") == EB_STORE_OK);
    ASSERT(eb_store_put_string(&store, "startup.url", "x") == EB_STORE_OK);
    memset(store.entries[0].key, 'k', sizeof(store.entries[0].key));
    ASSERT(eb_store_save(&store) == EB_STORE_OK);
    ASSERT(eb_settings_init());
    ASSERT(eb_settings_set_string("startup.url", "https://example.com"));
    ASSERT(restart());
    ASSERT(eb_settings_get_string("startup.url", value, sizeof(value)));
    ASSERT(strcmp(value, "https://example.com") == 0);
}

int main(void) {
    /* Keep the test away from the user's own settings, also without CTest. */
    setenv("HOME", SETTINGS_HOME, 1);
    printf("=== Settings Tests ===\n");
    RUN(test_first_start_has_no_settings);
    RUN(test_settings_are_read_after_a_restart);
    RUN(test_settings_can_be_changed_after_a_restart);
    RUN(test_damaged_file_is_ignored);
    RUN(test_damaged_entry_is_ignored);
    RUN(test_setting_saved_over_a_damaged_entry_is_kept);
    printf("\n%d passed, %d failed\n", s_pass, s_fail);
    return s_fail ? 1 : 0;
}
