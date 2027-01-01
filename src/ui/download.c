// SPDX-License-Identifier: MIT
#include "eBrowser/download.h"
#include "eBrowser/compat.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <time.h>

static uint64_t dl_now(void) {
    struct timespec ts; clock_gettime(CLOCK_REALTIME, &ts);
    return (uint64_t)ts.tv_sec;
}

void eb_dl_init(eb_download_mgr_t *dm, const char *dir) {
    if (!dm) return; memset(dm, 0, sizeof(*dm));
    dm->next_id = 1; dm->max_concurrent = 4;
    if (dir) strncpy(dm->default_dir, dir, EB_DL_PATH_MAX-1);
    else strcpy(dm->default_dir, "/tmp/downloads");
}
void eb_dl_destroy(eb_download_mgr_t *dm) { if (dm) memset(dm, 0, sizeof(*dm)); }

static eb_download_t *find_dl(eb_download_mgr_t *dm, int id) {
    for (int i = 0; i < dm->count; i++) if (dm->downloads[i].id == id) return &dm->downloads[i];
    return NULL;
}

static bool path_in_use(const eb_download_mgr_t *dm, const char *path) {
    for (int i = 0; i < dm->count; i++) {
        const eb_download_t *o = &dm->downloads[i];
        if (o->state != EB_DL_CANCELLED && strcmp(o->save_path, path) == 0) return true;
    }
    return false;
}

/* "report.pdf" becomes "report (1).pdf" when the list already has that file.
 * d is not counted in dm yet. */
static void make_unique_path(const eb_download_mgr_t *dm, eb_download_t *d) {
    char base[EB_DL_NAME_MAX];
    memcpy(base, d->filename, sizeof(base));
    const char *dot = strrchr(base, '.');
    if (!dot || dot == base) dot = base + strlen(base);
    for (int n = 1; n <= EB_DL_MAX && path_in_use(dm, d->save_path); n++) {
        char suffix[16];
        int slen = snprintf(suffix, sizeof(suffix), " (%d)", n);
        size_t ext = strlen(dot), stem = (size_t)(dot - base);
        if (ext > 32) ext = 32;
        if (stem + (size_t)slen + ext > sizeof(d->filename) - 1) stem = sizeof(d->filename) - 1 - (size_t)slen - ext;
        snprintf(d->filename, sizeof(d->filename), "%.*s%s%.*s", (int)stem, base, suffix, (int)ext, dot);
        snprintf(d->save_path, sizeof(d->save_path), "%s/%s", dm->default_dir, d->filename);
    }
}

int eb_dl_start(eb_download_mgr_t *dm, const char *url, const char *fn) {
    if (!dm || !url || dm->count >= EB_DL_MAX) return -1;
    if (dm->active_count >= dm->max_concurrent) return -2;
    eb_download_t *d = &dm->downloads[dm->count];
    memset(d, 0, sizeof(*d));
    d->id = dm->next_id++;
    strncpy(d->url, url, EB_DL_URL_MAX-1);
    if (fn) strncpy(d->filename, fn, EB_DL_NAME_MAX-1);
    else {
        /* The name is the last path segment: the query and fragment are not
         * part of the path, and a '/' inside them does not start a segment. */
        size_t path_len = strcspn(url, "?#");
        const char *last = NULL;
        /* The slashes before a host are not part of the path. They follow the
         * scheme ("https://host") or start the URL ("//host"). */
        size_t from = strspn(url, "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789+-.");
        if (from > 0 && strncmp(url + from, "://", 3) == 0) from += 3;
        else from = strncmp(url, "//", 2) == 0 ? 2 : 0;
        for (size_t i = from; i < path_len; i++) if (url[i] == '/') last = url + i;
        size_t name_len = last ? (size_t)(url + path_len - (last + 1)) : 0;
        if (name_len > 0) {
            if (name_len > EB_DL_NAME_MAX-1) name_len = EB_DL_NAME_MAX-1;
            memcpy(d->filename, last+1, name_len);
            d->filename[name_len] = '\0';
        }
        else strcpy(d->filename, "download");
    }
    snprintf(d->save_path, EB_DL_PATH_MAX, "%s/%s", dm->default_dir, d->filename);
    make_unique_path(dm, d);
    d->state = EB_DL_DOWNLOADING;
    d->started_at = dl_now();
    d->resumable = true;
    dm->count++; dm->active_count++;
    return d->id;
}

bool eb_dl_pause(eb_download_mgr_t *dm, int id) {
    eb_download_t *d = find_dl(dm, id);
    if (!d || d->state != EB_DL_DOWNLOADING) return false;
    d->state = EB_DL_PAUSED; dm->active_count--; return true;
}

bool eb_dl_resume(eb_download_mgr_t *dm, int id) {
    eb_download_t *d = find_dl(dm, id);
    if (!d || d->state != EB_DL_PAUSED || !d->resumable) return false;
    /* Same limit as eb_dl_start(): the download stays paused until a slot frees. */
    if (dm->active_count >= dm->max_concurrent) return false;
    d->state = EB_DL_DOWNLOADING; dm->active_count++; return true;
}

bool eb_dl_cancel(eb_download_mgr_t *dm, int id) {
    eb_download_t *d = find_dl(dm, id); if (!d) return false;
    if (d->state == EB_DL_COMPLETE || d->state == EB_DL_CANCELLED) return false; /* nothing to stop */
    if (d->state == EB_DL_DOWNLOADING) dm->active_count--;
    d->state = EB_DL_CANCELLED; return true;
}

bool eb_dl_retry(eb_download_mgr_t *dm, int id) {
    eb_download_t *d = find_dl(dm, id);
    if (!d || d->state != EB_DL_FAILED) return false;
    if (dm->active_count >= dm->max_concurrent) return false;
    d->state = EB_DL_DOWNLOADING; d->retry_count++;
    d->downloaded_bytes = 0; d->total_bytes = 0;   /* the size may differ this time */
    d->progress_percent = 0; d->speed_bps = 0;
    d->error[0] = '\0'; d->started_at = dl_now();
    dm->active_count++; return true;
}

bool eb_dl_remove(eb_download_mgr_t *dm, int id) {
    if (!dm) return false;
    for (int i = 0; i < dm->count; i++)
        if (dm->downloads[i].id == id) {
            if (dm->downloads[i].state == EB_DL_DOWNLOADING) dm->active_count--;
            for (int j = i; j < dm->count-1; j++) dm->downloads[j] = dm->downloads[j+1];
            dm->count--; return true;
        }
    return false;
}

eb_download_t *eb_dl_get(eb_download_mgr_t *dm, int id) { return find_dl(dm, id); }

void eb_dl_tick(eb_download_mgr_t *dm) {
    if (!dm) return;
    for (int i = 0; i < dm->count; i++) {
        eb_download_t *d = &dm->downloads[i];
        if (d->state != EB_DL_DOWNLOADING) continue;
        /* Simulate progress - in production this reads from HTTP stream */
        if (d->total_bytes > 0) {
            d->progress_percent = (int)(d->downloaded_bytes * 100 / d->total_bytes);
            if (d->downloaded_bytes >= d->total_bytes) {
                d->state = EB_DL_COMPLETE;
                d->completed_at = dl_now();
                d->progress_percent = 100;
                dm->active_count--;
                dm->total_downloaded += d->total_bytes;
            }
        }
    }
}
