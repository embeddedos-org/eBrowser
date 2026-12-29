// SPDX-License-Identifier: MIT
// Omnibox normalization — see include/eBrowser/omnibox.h.
#include "eBrowser/omnibox.h"
#include <ctype.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

static const char *kRecognisedSchemes[] = {
    "http://",
    "https://",
    "file://",
    "chrome://",
    "about:",
    "ftp://",
    NULL,
};

bool eb_omnibox_has_scheme(const char *s) {
    if (!s) return false;
    for (const char **p = kRecognisedSchemes; *p; p++) {
        size_t n = strlen(*p);
        /* case-insensitive scheme compare */
        size_t i = 0;
        for (; i < n && s[i]; i++) {
            char a = s[i];
            char b = (*p)[i];
            if (a >= 'A' && a <= 'Z') a = (char)(a - 'A' + 'a');
            if (b >= 'A' && b <= 'Z') b = (char)(b - 'A' + 'a');
            if (a != b) break;
        }
        if (i == n) return true;
    }
    return false;
}

/* URI schemes that are followed by digits in ordinary input (tel:123,
 * mailto:123, javascript:1). A label with one of these names is not a host;
 * the web app's address bar leaves these as searches too. */
static const char *const kNotHosts[] = {
    "about", "blob", "chrome", "data", "file", "ftp", "http", "https",
    "javascript", "mailto", "sms", "tel", "vbscript", "ws", "wss", NULL,
};

static bool is_scheme_name(const char *s, size_t len) {
    for (const char *const *p = kNotHosts; *p; p++) {
        if (strlen(*p) != len) continue;
        size_t i = 0;
        for (; i < len; i++) {
            char a = s[i];
            if (a >= 'A' && a <= 'Z') a = (char)(a - 'A' + 'a');
            if (a != (*p)[i]) break;
        }
        if (i == len) return true;
    }
    return false;
}

/* True if the host span [s, s+len) is "<label>:<port>": a label with at
 * least one letter that is not a scheme name, then one ':' and a port from
 * 1 to 65535. An all-digit label stays a search, so times, ratios and verse
 * references (10:30, 16:9, 3:16) are not opened as hosts. */
static bool is_host_port(const char *s, size_t len) {
    const char *colon = memchr(s, ':', len);
    if (!colon || colon == s) return false;

    bool label_letter = false;
    for (const char *p = s; p < colon; p++) {
        if ((*p >= 'a' && *p <= 'z') || (*p >= 'A' && *p <= 'Z')) {
            label_letter = true;
        }
    }
    if (!label_letter || is_scheme_name(s, (size_t)(colon - s))) return false;

    size_t port_len = len - (size_t)(colon + 1 - s);
    if (port_len == 0 || port_len > 5) return false;
    unsigned long port = 0;
    for (size_t i = 0; i < port_len; i++) {
        char c = colon[1 + i];
        if (c < '0' || c > '9') return false;
        port = port * 10 + (unsigned long)(c - '0');
    }
    return port >= 1 && port <= 65535;
}

/* RFC-ish hostname detector. Accepts:
 *   foo.com[/path][?query][#frag]
 *   foo.bar.baz
 *   127.0.0.1, [::1]
 *   localhost
 *   host:port with a port of 1-65535, dotted or not (intranet:8080[/path]);
 *   the label needs a letter and must not be a scheme name (tel, mailto, ...)
 * Rejects strings with internal whitespace.
 */
bool eb_omnibox_looks_like_url(const char *s) {
    if (!s || !*s) return false;
    if (strchr(s, ' ') || strchr(s, '\t')) return false;

    /* localhost (with optional port/path) */
    if (strncmp(s, "localhost", 9) == 0 &&
        (s[9] == '\0' || s[9] == '/' || s[9] == ':' || s[9] == '?' || s[9] == '#')) {
        return true;
    }

    /* IPv6-literal in brackets */
    if (s[0] == '[') {
        size_t n = strspn(s + 1, "0123456789abcdefABCDEF:.");
        const char *after = s + 1 + n;
        if (*after != ']' || !memchr(s + 1, ':', n)) return false;
        after++;
        return *after == '\0' || strchr(":/?#", *after) != NULL;
    }

    /* Walk up to the first '/' '?' '#' or end — that span is the host. */
    const char *end = s;
    while (*end && *end != '/' && *end != '?' && *end != '#') end++;
    size_t host_len = (size_t)(end - s);
    if (host_len == 0 || host_len > 253) return false;

    bool has_dot = false;
    bool has_alnum = false;
    for (size_t i = 0; i < host_len; i++) {
        char c = s[i];
        if (c == '.') {
            has_dot = true;
        } else if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
                   (c >= '0' && c <= '9')) {
            has_alnum = true;
        } else if (c == '-' || c == ':') {
            /* allowed (port separator, hyphen) */
        } else {
            return false;
        }
    }
    if (!has_dot) return is_host_port(s, host_len);
    return has_alnum;
}

/* Conservative URL-encoder for query strings — encodes anything that isn't
 * unreserved or one of '-' '_' '.' '~'. Returns false if dst is too small. */
static bool url_encode(const char *src, char *dst, size_t dstsz) {
    static const char hex[] = "0123456789ABCDEF";
    size_t o = 0;
    for (; *src; src++) {
        unsigned char c = (unsigned char)*src;
        bool unreserved = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
                          (c >= '0' && c <= '9') ||
                          c == '-' || c == '_' || c == '.' || c == '~';
        if (unreserved) {
            if (o + 1 >= dstsz) return false;
            dst[o++] = (char)c;
        } else if (c == ' ') {
            if (o + 1 >= dstsz) return false;
            dst[o++] = '+';
        } else {
            if (o + 3 >= dstsz) return false;
            dst[o++] = '%';
            dst[o++] = hex[(c >> 4) & 0xF];
            dst[o++] = hex[c & 0xF];
        }
    }
    if (o >= dstsz) return false;
    dst[o] = '\0';
    return true;
}

bool eb_omnibox_normalize(const char *user_input, char *out, size_t outsz,
                          const char *search_prefix) {
    if (!user_input || !out || outsz < 2) return false;

    /* Trim leading/trailing whitespace. */
    while (*user_input == ' ' || *user_input == '\t') user_input++;
    if (*user_input == '\0') return false;

    char trimmed[2048];
    size_t in_len = strlen(user_input);
    if (in_len >= sizeof(trimmed)) return false;
    memcpy(trimmed, user_input, in_len);
    trimmed[in_len] = '\0';
    while (in_len > 0 && (trimmed[in_len - 1] == ' ' || trimmed[in_len - 1] == '\t' ||
                          trimmed[in_len - 1] == '\n' || trimmed[in_len - 1] == '\r')) {
        trimmed[--in_len] = '\0';
    }
    if (in_len == 0) return false;

    if (eb_omnibox_has_scheme(trimmed)) {
        /* Part of an address is a different address. */
        if (in_len >= outsz) return false;
        memcpy(out, trimmed, in_len + 1);
        return true;
    }

    if (eb_omnibox_looks_like_url(trimmed)) {
        int n = snprintf(out, outsz, "https://%s", trimmed);
        return n > 0 && (size_t)n < outsz;
    }

    /* Treat as search query. */
    const char *prefix = search_prefix ? search_prefix : EB_OMNIBOX_DEFAULT_SEARCH;
    size_t plen = strlen(prefix);
    if (plen + 1 >= outsz) return false;
    memcpy(out, prefix, plen);
    return url_encode(trimmed, out + plen, outsz - plen);
}
