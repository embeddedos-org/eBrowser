// SPDX-License-Identifier: MIT
// The part of SDL2 that port/sdl2/main_sdl2.c uses, without a screen. Names,
// signatures and event fields are those of SDL2; the window is only a size, and
// the clock advances in SDL_Delay(). Include it from one source file only.
#ifndef EB_FAKE_SDL_H
#define EB_FAKE_SDL_H

#include <stdint.h>

typedef uint8_t  Uint8;
typedef uint16_t Uint16;
typedef uint32_t Uint32;
typedef int32_t  Sint32;
typedef Sint32   SDL_Keycode;

typedef struct { int w, h; } SDL_Window;
typedef struct { int unused; } SDL_Renderer;
typedef struct { int w, h; } SDL_Texture;
typedef struct { int x, y, w, h; } SDL_Rect;

enum { SDL_INIT_VIDEO = 0x20 };
enum { SDL_WINDOW_SHOWN = 0x4, SDL_WINDOW_RESIZABLE = 0x20, SDL_WINDOW_FULLSCREEN_DESKTOP = 0x1001 };
enum { SDL_RENDERER_SOFTWARE = 1, SDL_RENDERER_ACCELERATED = 2, SDL_RENDERER_PRESENTVSYNC = 4 };
enum { SDL_WINDOWPOS_CENTERED = 0x2FFF0000 };
enum { SDL_PIXELFORMAT_ARGB8888 = 1, SDL_TEXTUREACCESS_STREAMING = 1 };
enum { SDL_BUTTON_LEFT = 1, SDL_BUTTON_MIDDLE = 2, SDL_BUTTON_RIGHT = 3 };
enum { KMOD_SHIFT = 0x3, KMOD_CTRL = 0xC0, KMOD_ALT = 0x300 };
enum { SDL_WINDOWEVENT_RESIZED = 5, SDL_WINDOWEVENT_SIZE_CHANGED = 6 };
enum {
    SDL_QUIT = 0x100, SDL_WINDOWEVENT = 0x200, SDL_KEYDOWN = 0x300, SDL_TEXTINPUT = 0x303,
    SDL_MOUSEMOTION = 0x400, SDL_MOUSEBUTTONDOWN, SDL_MOUSEBUTTONUP
};
enum {
    SDLK_BACKSPACE = 8, SDLK_TAB = 9, SDLK_RETURN = 13, SDLK_ESCAPE = 27,
    SDLK_PLUS = '+', SDLK_MINUS = '-', SDLK_EQUALS = '=',
    SDLK_b = 'b', SDLK_d = 'd', SDLK_h = 'h', SDLK_j = 'j', SDLK_l = 'l',
    SDLK_n = 'n', SDLK_r = 'r', SDLK_t = 't', SDLK_w = 'w', SDLK_DELETE = 127,
    SDLK_F5 = 0x4000003E, SDLK_F11 = 0x40000044, SDLK_F12, SDLK_HOME = 0x4000004A,
    SDLK_END = 0x4000004D, SDLK_RIGHT = 0x4000004F, SDLK_LEFT, SDLK_DOWN, SDLK_UP,
    SDLK_KP_ENTER = 0x40000058
};

typedef union {
    Uint32 type;
    struct { Uint32 type; Uint8 event; Sint32 data1, data2; } window;
    struct { Uint32 type; Sint32 x, y; } motion;
    struct { Uint32 type; Uint8 button; Sint32 x, y; } button;
    struct { Uint32 type; struct { SDL_Keycode sym; Uint16 mod; } keysym; } key;
    struct { Uint32 type; char text[32]; } text;
} SDL_Event;

static SDL_Window   s_fake_window;
static SDL_Renderer s_fake_renderer;
static SDL_Texture  s_fake_texture;
static Uint32       s_fake_ticks;
static int          s_fake_resized;

static inline int SDL_Init(Uint32 flags) { (void)flags; return 0; }
static inline void SDL_Quit(void) {}
static inline const char *SDL_GetError(void) { return ""; }
static inline Uint32 SDL_GetTicks(void) { return s_fake_ticks; }
static inline void SDL_Delay(Uint32 ms) { s_fake_ticks += ms; }
static inline void SDL_StartTextInput(void) {}
static inline void SDL_StopTextInput(void) {}

static inline SDL_Window *SDL_CreateWindow(const char *title, int x, int y, int w, int h, Uint32 flags) {
    (void)title; (void)x; (void)y; (void)flags;
    s_fake_window.w = w;
    s_fake_window.h = h;
    return &s_fake_window;
}
static inline void SDL_DestroyWindow(SDL_Window *win) { (void)win; }
static inline void SDL_SetWindowMinimumSize(SDL_Window *win, int w, int h) { (void)win; (void)w; (void)h; }
static inline int SDL_SetWindowFullscreen(SDL_Window *win, Uint32 flags) { (void)win; (void)flags; return 0; }
static inline void SDL_SetWindowSize(SDL_Window *win, int w, int h) {
    win->w = w;
    win->h = h;
    s_fake_resized = 1;
}
static inline void SDL_GetWindowSize(SDL_Window *win, int *w, int *h) {
    if (w) *w = win->w;
    if (h) *h = win->h;
}

static inline SDL_Renderer *SDL_CreateRenderer(SDL_Window *win, int index, Uint32 flags) {
    (void)win; (void)index; (void)flags;
    return &s_fake_renderer;
}
static inline void SDL_DestroyRenderer(SDL_Renderer *r) { (void)r; }
static inline SDL_Texture *SDL_CreateTexture(SDL_Renderer *r, Uint32 format, int access, int w, int h) {
    (void)r; (void)format; (void)access;
    s_fake_texture.w = w;
    s_fake_texture.h = h;
    return &s_fake_texture;
}
static inline void SDL_DestroyTexture(SDL_Texture *t) { (void)t; }
static inline int SDL_UpdateTexture(SDL_Texture *t, const SDL_Rect *rect, const void *pixels, int pitch) {
    (void)t; (void)rect; (void)pixels; (void)pitch;
    return 0;
}
static inline int SDL_RenderClear(SDL_Renderer *r) { (void)r; return 0; }
static inline int SDL_RenderCopy(SDL_Renderer *r, SDL_Texture *t, const SDL_Rect *src, const SDL_Rect *dst) {
    (void)r; (void)t; (void)src; (void)dst;
    return 0;
}
static inline void SDL_RenderPresent(SDL_Renderer *r) { (void)r; }

/* The only event the stand-in makes itself is the resize; a test sends the rest. */
static inline int SDL_PollEvent(SDL_Event *ev) {
    if (!s_fake_resized) return 0;
    s_fake_resized = 0;
    ev->window.type = SDL_WINDOWEVENT;
    ev->window.event = SDL_WINDOWEVENT_SIZE_CHANGED;
    ev->window.data1 = s_fake_window.w;
    ev->window.data2 = s_fake_window.h;
    return 1;
}

#endif /* EB_FAKE_SDL_H */
