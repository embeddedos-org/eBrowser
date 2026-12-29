// SPDX-License-Identifier: MIT
#include "eBrowser/download.h"
#include <stdio.h>
#include <string.h>

static int s_pass = 0, s_fail = 0, s_cur_fail = 0;
#define TEST(name) static void name(void)
#define RUN(name) do { printf("  %s... ", #name); s_cur_fail = 0; name(); \
    if (s_cur_fail) s_fail++; else { printf("PASS\n"); s_pass++; } } while(0)
#define ASSERT(cond) do { if(!(cond)) { printf("FAIL: %s:%d: %s\n", __FILE__, __LINE__, #cond); s_cur_fail = 1; return; } } while(0)

static const char *name_for(const char *url) {
    static eb_download_mgr_t dm;
    eb_dl_init(&dm, "/dl");
    int id = eb_dl_start(&dm, url, NULL);
    if (id <= 0) return "";
    return eb_dl_get(&dm, id)->filename;
}

static const char *path_for(const char *url) {
    static eb_download_mgr_t dm;
    eb_dl_init(&dm, "/dl");
    int id = eb_dl_start(&dm, url, NULL);
    if (id <= 0) return "";
    return eb_dl_get(&dm, id)->save_path;
}

TEST(test_name_from_last_path_segment) {
    ASSERT(strcmp(name_for("https://example.com/files/report.pdf"), "report.pdf") == 0);
}

TEST(test_name_ignores_query) {
    ASSERT(strcmp(name_for("https://example.com/files/report.pdf?version=2"), "report.pdf") == 0);
    ASSERT(strcmp(path_for("https://example.com/files/report.pdf?version=2"), "/dl/report.pdf") == 0);
}

TEST(test_name_ignores_fragment) {
    ASSERT(strcmp(name_for("https://example.com/files/report.pdf#page=3"), "report.pdf") == 0);
}

TEST(test_slash_in_query_does_not_start_a_segment) {
    ASSERT(strcmp(name_for("https://example.com/get/archive.zip?next=/home/index.html"), "archive.zip") == 0);
}

TEST(test_same_name_gets_a_number) {
    static eb_download_mgr_t dm;
    eb_dl_init(&dm, "/dl");

    int a = eb_dl_start(&dm, "https://a.test/report.pdf", NULL);
    int b = eb_dl_start(&dm, "https://b.test/report.pdf", NULL);
    int c = eb_dl_start(&dm, "https://c.test/report.pdf", NULL);
    ASSERT(strcmp(eb_dl_get(&dm, a)->save_path, "/dl/report.pdf") == 0);
    ASSERT(strcmp(eb_dl_get(&dm, b)->save_path, "/dl/report (1).pdf") == 0);
    ASSERT(strcmp(eb_dl_get(&dm, c)->save_path, "/dl/report (2).pdf") == 0);
    ASSERT(eb_dl_cancel(&dm, a));
    int d = eb_dl_start(&dm, "https://d.test/report.pdf", NULL);
    ASSERT(strcmp(eb_dl_get(&dm, d)->save_path, "/dl/report.pdf") == 0);
}

TEST(test_trailing_slash_falls_back_to_download) {
    ASSERT(strcmp(name_for("https://example.com/files/"), "download") == 0);
    ASSERT(strcmp(name_for("https://example.com/files/?page=2"), "download") == 0);
}

TEST(test_explicit_filename_is_kept) {
    static eb_download_mgr_t dm;
    eb_dl_init(&dm, "/dl");
    int id = eb_dl_start(&dm, "https://example.com/a.bin?x=1", "chosen.bin");
    ASSERT(id > 0);
    ASSERT(strcmp(eb_dl_get(&dm, id)->filename, "chosen.bin") == 0);
}

/* Fill every download slot; returns the ids in ids[0..max_concurrent-1]. */
static void start_max(eb_download_mgr_t *dm, int *ids) {
    eb_dl_init(dm, "/dl");
    for (int i = 0; i < dm->max_concurrent; i++) {
        char url[64];
        snprintf(url, sizeof url, "https://example.com/f%d.bin", i);
        ids[i] = eb_dl_start(dm, url, NULL);
    }
}

TEST(test_resume_waits_for_a_free_slot) {
    static eb_download_mgr_t dm;
    int ids[8];
    start_max(&dm, ids);
    ASSERT(dm.active_count == dm.max_concurrent);
    ASSERT(eb_dl_pause(&dm, ids[0]));
    int extra = eb_dl_start(&dm, "https://example.com/extra.bin", NULL);
    ASSERT(extra > 0);
    /* All slots are taken again: the paused download must stay paused. */
    ASSERT(!eb_dl_resume(&dm, ids[0]));
    ASSERT(eb_dl_get(&dm, ids[0])->state == EB_DL_PAUSED);
    ASSERT(dm.active_count == dm.max_concurrent);
    /* Once a slot frees, it resumes. */
    ASSERT(eb_dl_cancel(&dm, extra));
    ASSERT(eb_dl_resume(&dm, ids[0]));
    ASSERT(eb_dl_get(&dm, ids[0])->state == EB_DL_DOWNLOADING);
    ASSERT(dm.active_count == dm.max_concurrent);
}

TEST(test_retry_waits_for_a_free_slot) {
    static eb_download_mgr_t dm;
    int ids[8];
    start_max(&dm, ids);
    /* A download fails, and its slot goes to a new one. */
    eb_download_t *d = eb_dl_get(&dm, ids[1]);
    d->state = EB_DL_FAILED; dm.active_count--;
    int extra = eb_dl_start(&dm, "https://example.com/extra.bin", NULL);
    ASSERT(extra > 0);
    ASSERT(!eb_dl_retry(&dm, ids[1]));
    ASSERT(d->state == EB_DL_FAILED);
    ASSERT(d->retry_count == 0);
    ASSERT(dm.active_count == dm.max_concurrent);
    ASSERT(eb_dl_pause(&dm, extra));
    ASSERT(eb_dl_retry(&dm, ids[1]));
    ASSERT(d->state == EB_DL_DOWNLOADING);
    ASSERT(d->retry_count == 1);
    ASSERT(dm.active_count == dm.max_concurrent);
}

TEST(test_resume_with_a_free_slot_still_works) {
    static eb_download_mgr_t dm;
    eb_dl_init(&dm, "/dl");
    int id = eb_dl_start(&dm, "https://example.com/a.bin", NULL);
    ASSERT(eb_dl_pause(&dm, id));
    ASSERT(dm.active_count == 0);
    ASSERT(eb_dl_resume(&dm, id));
    ASSERT(dm.active_count == 1);
}

int main(void) {
    printf("=== Download Tests ===\n");
    RUN(test_same_name_gets_a_number);
    RUN(test_name_from_last_path_segment); RUN(test_name_ignores_query);
    RUN(test_name_ignores_fragment); RUN(test_slash_in_query_does_not_start_a_segment);
    RUN(test_trailing_slash_falls_back_to_download); RUN(test_explicit_filename_is_kept);
    RUN(test_resume_waits_for_a_free_slot); RUN(test_retry_waits_for_a_free_slot);
    RUN(test_resume_with_a_free_slot_still_works);
    printf("\nResults: %d passed, %d failed\n", s_pass, s_fail);
    return s_fail > 0 ? 1 : 0;
}
