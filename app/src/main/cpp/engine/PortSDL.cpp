#include "PortSDL.h"

#include <cstdio>
#include <cstdlib>
#include <cmath>
#include <cstdarg>

static SDL_Window*   gWindow   = NULL;
static SDL_Renderer* gRenderer = NULL;
static SDL_Texture*  gTexture  = NULL;
static SDL_Surface*  gBack     = NULL;
static bool          gFull     = true;

void PortFatal(const char* fmt, ...) {
    char msg[768];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(msg, sizeof msg, fmt, ap);
    va_end(ap);
    SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "%s", msg);
    SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Zelda: Oni Link Begins", msg, gWindow);
    exit(1);
}

SDL_Surface* PortLoadImage(const char* file) {
    SDL_Surface* s = (IMG_Load)(file);           // parentheses: call the real function, not the macro
    if (!s) PortFatal("Cannot load image \"%s\":\n%s", file, SDL_GetError());
    return s;
}

SDL_Surface* PortInitVideo() {
    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "0");   // crisp pixels, like the original
    zelda_port_crumb("video: creating window");

    gWindow = SDL_CreateWindow("Oni Link Begins", SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED,
                               640, 480, SDL_WINDOW_SHOWN | SDL_WINDOW_FULLSCREEN_DESKTOP);
    if (!gWindow) {
        printf("Could not create window : %s\n", SDL_GetError());
        exit(-1);
    }
    SDL_Surface* icon = SDL_LoadBMP("data/images/logos/graal.ico");
    if (icon) {
        SDL_SetColorKey(icon, SDL_TRUE, SDL_MapRGB(icon->format, 0, 0, 0));
        SDL_SetWindowIcon(gWindow, icon);
        SDL_FreeSurface(icon);
    }
    SDL_ShowCursor(SDL_DISABLE);

    zelda_port_crumb("video: creating renderer");
    gRenderer = SDL_CreateRenderer(gWindow, -1, SDL_RENDERER_ACCELERATED);
    if (!gRenderer) gRenderer = SDL_CreateRenderer(gWindow, -1, SDL_RENDERER_SOFTWARE);
    if (!gRenderer) {
        printf("Could not create renderer : %s\n", SDL_GetError());
        exit(-1);
    }
    SDL_RenderSetLogicalSize(gRenderer, 320, 240);

    zelda_port_crumb("video: creating texture");
    gTexture = SDL_CreateTexture(gRenderer, SDL_PIXELFORMAT_RGB888, SDL_TEXTUREACCESS_STREAMING, 320, 240);
    // Same surface layout as SDL_CreateRGBSurface(0,320,240,32,0,0,0,0) used everywhere in the engine.
    gBack = SDL_CreateRGBSurface(0, 320, 240, 32, 0, 0, 0, 0);
    if (!gTexture || !gBack) {
        printf("Could not create back buffer : %s\n", SDL_GetError());
        exit(-1);
    }
    SDL_FillRect(gBack, NULL, SDL_MapRGB(gBack->format, 0, 0, 0));
    return gBack;
}

void PortPresent(SDL_Surface* back) {
    if (!gRenderer || !gTexture || !back) return;
    SDL_UpdateTexture(gTexture, NULL, back->pixels, back->pitch);
    SDL_SetRenderDrawColor(gRenderer, 0, 0, 0, 255);
    SDL_RenderClear(gRenderer);
    SDL_RenderCopy(gRenderer, gTexture, NULL, NULL);
    SDL_RenderPresent(gRenderer);
}

void PortToggleFullscreen() {
    if (!gWindow) return;
    gFull = !gFull;
    SDL_SetWindowFullscreen(gWindow, gFull ? SDL_WINDOW_FULLSCREEN_DESKTOP : 0);
    SDL_ShowCursor(gFull ? SDL_DISABLE : SDL_ENABLE);
}

void PortShutdownVideo() {
    if (gTexture)  SDL_DestroyTexture(gTexture);
    if (gRenderer) SDL_DestroyRenderer(gRenderer);
    if (gWindow)   SDL_DestroyWindow(gWindow);
    if (gBack)     SDL_FreeSurface(gBack);
    gTexture = NULL; gRenderer = NULL; gWindow = NULL; gBack = NULL;
}

int filledEllipseRGBA(SDL_Surface* dst, Sint16 x, Sint16 y, Sint16 rx, Sint16 ry,
                      Uint8 r, Uint8 g, Uint8 b, Uint8 a) {
    if (!dst || rx < 0 || ry < 0) return -1;
    Uint32 color = SDL_MapRGBA(dst->format, r, g, b, a);
    for (int dy = -ry; dy <= ry; dy++) {
        double t = ry > 0 ? (double)dy / ry : 0.0;
        int dx = (int)(rx * std::sqrt(1.0 - t * t) + 0.5);
        SDL_Rect span = { x - dx, y + dy, 2 * dx + 1, 1 };
        SDL_FillRect(dst, &span, color);      // SDL clips against the surface
    }
    return 0;
}
