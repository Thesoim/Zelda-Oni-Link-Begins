// SDL 1.2 -> SDL2 compatibility layer used by the Android port of Zelda: Oni Link Begins.
// Every engine source includes this instead of <SDL/SDL.h>.
#ifndef __PORT_SDL_H__
#define __PORT_SDL_H__

#include <SDL.h>
#include <SDL_image.h>
#include <SDL_mixer.h>

// ---- checked loading ------------------------------------------------------------
// The original code uses the result of IMG_Load() immediately (image->format ...), so a file that
// cannot be loaded used to end in a NULL-pointer crash. All 88 call sites now go through this
// function: it logs the file and SDL's reason, tells the player, and exits cleanly.
SDL_Surface* PortLoadImage(const char* file);
#define IMG_Load(file) PortLoadImage(file)
// Logs (SDL_LogError -> logcat on Android), shows a message box and exits with status 1.
void PortFatal(const char* fmt, ...);

// ---- SDL 1.2 flags that only exist for source compatibility -------------------
#define SDL_SRCCOLORKEY 1      // SDL_SetColorKey(surface, SDL_SRCCOLORKEY, key) == "enable colour key"
#define SDL_HWSURFACE   0
#define SDL_SWSURFACE   0

// SDL_DisplayFormat(): returns a NEW surface (the old one is left to the caller, as in SDL 1.2).
static inline SDL_Surface* SDL_DisplayFormat(SDL_Surface* s) {
    return SDL_ConvertSurfaceFormat(s, SDL_PIXELFORMAT_ARGB8888, 0);
}

// ---- video: window + renderer + 320x240 back buffer ---------------------------
// Creates the window and returns the 320x240 RGB surface the game draws into.
SDL_Surface* PortInitVideo();
// Uploads the back buffer and presents it, letter-boxed, keeping the 4:3 aspect.
void PortPresent(SDL_Surface* backBuffer);
void PortToggleFullscreen();
void PortShutdownVideo();

// Replacement for SDL_gfx's filledEllipseRGBA() (the only SDL_gfx call the game makes: the circular
// screen-transition effect). Not anti-aliased, same as the original function.
int filledEllipseRGBA(SDL_Surface* dst, Sint16 x, Sint16 y, Sint16 rx, Sint16 ry,
                      Uint8 r, Uint8 g, Uint8 b, Uint8 a);

// ---- Android bridge (implemented in glue/android_entry.cpp; stubs in tools/host-test) ----------
extern "C" {
// Called when the game switches screen: ui = 1 during actual gameplay (touch buttons visible),
// 0 in menus/title/map/other screens; mode = the engine's own screen number.
void zelda_port_set_ui_mode(int ui, int mode);
// Pushes the port settings to the Android layer (touch visibility, opacity %, size %, vibration, hide with pad).
void zelda_port_apply_settings(int touch, int alphaPct, int scalePct, int haptics, int hidePad);
// Layout editing: the Android layer lets the player drag/resize the buttons while on != 0.
void zelda_port_edit_layout(int on);
void zelda_port_reset_layout();
// Text rendering for Arabic (shaping + right-to-left) through Android's text engine.
// Returns malloc'd ARGB pixels (caller frees), size in *w,*h; NULL on failure.
unsigned int* zelda_port_render_text(const char* utf8, int px, int* w, int* h);
// Greedy word wrap: writes the UTF-16 start index of every line into offsets; returns the line count.
int zelda_port_wrap_text(const char* utf8, int maxW, int px, int* offsets, int maxOut);
// Records the current startup step for the in-app crash report.
void zelda_port_crumb(const char* step);
}

#endif
