// SPDX-License-Identifier: MIT
// ASCII character classification that does not depend on the C locale.
//
// HTML, CSS, URLs and HTTP headers are defined in terms of ASCII letters,
// digits and whitespace. The <ctype.h> functions answer for the current
// locale instead: once anything calls setlocale(), isalpha() and tolower()
// may accept or change bytes >= 0x80, which are UTF-8 lead and continuation
// bytes here, and tolower('I') is not 'i' in a Turkish single-byte locale.
//
// These helpers give the answer of the "C" locale in every locale. They are
// false (and eb_ascii_tolower() is the identity) for every value outside
// 0..127, including EOF and a negative char, so no cast is needed for safety.
#ifndef eBrowser_ASCII_H
#define eBrowser_ASCII_H

#include <stdbool.h>

static inline bool eb_is_ascii_digit(int c) {
    return c >= '0' && c <= '9';
}

static inline bool eb_is_ascii_alpha(int c) {
    return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z');
}

static inline bool eb_is_ascii_alnum(int c) {
    return eb_is_ascii_alpha(c) || eb_is_ascii_digit(c);
}

static inline bool eb_is_ascii_xdigit(int c) {
    return eb_is_ascii_digit(c) || (c >= 'A' && c <= 'F') || (c >= 'a' && c <= 'f');
}

// Space, \t, \n, \v, \f and \r: the set isspace() has in the "C" locale.
static inline bool eb_is_ascii_space(int c) {
    return c == ' ' || (c >= '\t' && c <= '\r');
}

static inline int eb_ascii_tolower(int c) {
    return (c >= 'A' && c <= 'Z') ? c + ('a' - 'A') : c;
}

#endif /* eBrowser_ASCII_H */
