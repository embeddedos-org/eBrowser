// SPDX-License-Identifier: MIT
// A click in the desktop window reaches the control that is drawn under the
// pointer, at every window size. Runs the real entry point, main_sdl2.c: a
// button is laid over the page, and the mouse is pressed where the window shows
// it. The file also compiles against the real SDL2 instead of tests/fake_sdl2.
#define SDL_MAIN_HANDLED
#include <SDL.h>
#include <string.h>

static int next_event(SDL_Event *ev);

#define main ebrowser_main
#define SDL_PollEvent next_event
#define eb_browser_deinit skip_browser_deinit
#include "../port/sdl2/main_sdl2.c"
#undef eb_browser_deinit
#undef SDL_PollEvent
#undef main

/* The real one saves bookmarks and settings to the user's profile. */
void skip_browser_deinit(eb_browser_t *browser) { (void)browser; }

/* The port layer provides this for the real browser; the test opens nothing. */
bool eb_platform_open_url_in_system_browser(const char *url) {
    (void)url;
    return false;
}

static const struct { int w, h; } WINDOWS[] = {
    {  640,  400 }, { 1280,  800 }, { 1920, 1200 },  /* drawn 1:1 */
    { 2560, 1440 }, { 3840, 2160 },                  /* larger both ways */
    { 2560, 1080 }, { 1200, 1920 },                  /* larger one way */
};
/* Centre of the button, in percent of the surface. */
static const struct { int x, y; } SPOTS[] = { { 10, 10 }, { 50, 50 }, { 90, 90 } };

#define COUNT(a) ((int)(sizeof(a) / sizeof((a)[0])))
#define BTN_W 60
#define BTN_H 30
#define WAIT_FRAMES 20  /* 100 ms: longer than LVGL's input period */

static lv_obj_t *s_button;
static int s_window_no, s_spot_no, s_step, s_wait;
static int s_clicks, s_pass, s_fail;

static void on_click(lv_event_t *e) {
    (void)e;
    s_clicks++;
}

/* Where the window shows the centre of the button. */
static int shown_x(void) { return (s_w * SPOTS[s_spot_no].x / 100) * WINDOWS[s_window_no].w / s_w; }
static int shown_y(void) { return (s_h * SPOTS[s_spot_no].y / 100) * WINDOWS[s_window_no].h / s_h; }

/* Stands in for SDL_PollEvent in the main loop: one step every WAIT_FRAMES. */
static int next_event(SDL_Event *ev) {
    if (SDL_PollEvent(ev)) return 1;
    if (s_wait > 0) { s_wait--; return 0; }
    s_wait = WAIT_FRAMES;
    memset(ev, 0, sizeof(*ev));

    switch (s_step++) {
        case 0:
            if (s_window_no == COUNT(WINDOWS)) { ev->type = SDL_QUIT; return 1; }
            SDL_SetWindowSize(s_window, WINDOWS[s_window_no].w, WINDOWS[s_window_no].h);
            return 0;
        case 1:
            if (!s_button) {
                s_button = lv_button_create(lv_layer_top());
                lv_obj_set_size(s_button, BTN_W, BTN_H);
                lv_obj_add_event_cb(s_button, on_click, LV_EVENT_CLICKED, NULL);
            }
            lv_obj_set_pos(s_button, s_w * SPOTS[s_spot_no].x / 100 - BTN_W / 2,
                                     s_h * SPOTS[s_spot_no].y / 100 - BTN_H / 2);
            s_clicks = 0;
            return 0;
        case 2:
            ev->type = SDL_MOUSEMOTION;
            ev->motion.x = shown_x();
            ev->motion.y = shown_y();
            return 1;
        case 3:
        case 4:
            ev->type = s_step == 4 ? SDL_MOUSEBUTTONDOWN : SDL_MOUSEBUTTONUP;
            ev->button.button = SDL_BUTTON_LEFT;
            ev->button.x = shown_x();
            ev->button.y = shown_y();
            return 1;
        default:
            printf("  window %4dx%-4d button shown at %4d,%-4d pointer at %4d,%-4d ... %s\n",
                   WINDOWS[s_window_no].w, WINDOWS[s_window_no].h, shown_x(), shown_y(),
                   s_mouse_x, s_mouse_y, s_clicks == 1 ? "PASS" : "FAIL: the click missed the button");
            if (s_clicks == 1) s_pass++; else s_fail++;
            s_step = 1;
            if (++s_spot_no == COUNT(SPOTS)) { s_spot_no = 0; s_step = 0; s_window_no++; }
            return 0;
    }
}

int main(void) {
    char name[] = "eBrowser";
    char *argv[] = { name, NULL };
    printf("=== Desktop pointer tests ===\n");
    int rc = ebrowser_main(1, argv);
    printf("Results: %d passed, %d failed\n", s_pass, s_fail);
    return rc != 0 || s_fail != 0 || s_pass != COUNT(WINDOWS) * COUNT(SPOTS);
}
