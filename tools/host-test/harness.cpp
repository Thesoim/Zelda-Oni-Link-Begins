// Host-test harness: scripted keyboard, frame dumping, and stand-ins for the Android bridge.
// Every engine source file is the real, patched one; only video presentation/bridge calls are replaced.
#include <SDL.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
#include <unistd.h>
#include <sys/wait.h>
#include <dlfcn.h>

static int gFrame = 0;
static int gMode = -1;
int zelda_engine_main(int, char**);

// ------------------------------------------------------------------ bridge stand-ins
extern "C" void zelda_port_crumb(const char*) {}
extern "C" void zelda_port_set_ui_mode(int ui, int mode) { gMode = mode; fprintf(stderr, "[ui=%d mode=%d frame=%d]\n", ui, mode, gFrame); }
extern "C" void zelda_port_apply_settings(int t, int a, int s, int h, int p) { fprintf(stderr, "[settings touch=%d alpha=%d scale=%d haptics=%d hidepad=%d]\n", t, a, s, h, p); }
extern "C" void zelda_port_edit_layout(int on) { fprintf(stderr, "[edit layout %d]\n", on); }
extern "C" void zelda_port_reset_layout() { fprintf(stderr, "[reset layout]\n"); }

static FILE *toPy = NULL, *fromPy = NULL;
static void startPy() {
    if (toPy) return;
    int a[2], b[2];
    if (pipe(a) || pipe(b)) exit(3);
    if (fork() == 0) {
        dup2(a[0], 0); dup2(b[1], 1); close(a[1]); close(b[0]);
        const char* dir = getenv("ARSERVER");
        execlp("python3", "python3", dir ? dir : "arserver.py", (char*)NULL);
        _exit(4);
    }
    close(a[0]); close(b[1]);
    toPy = fdopen(a[1], "w"); fromPy = fdopen(b[0], "r");
}
static std::string esc(const char* s) {
    std::string o;
    for (; *s; s++) { if (*s == '\n') o += "\\n"; else if (*s == '\t') o += "\\t"; else o += *s; }
    return o;
}
extern "C" unsigned int* zelda_port_render_text(const char* utf8, int px, int* w, int* h) {
    startPy();
    fprintf(toPy, "R\t%d\t%s\n", px, esc(utf8).c_str()); fflush(toPy);
    int hdr[2];
    if (fread(hdr, 4, 2, fromPy) != 2) return NULL;
    unsigned int* p = (unsigned int*)malloc((size_t)hdr[0] * hdr[1] * 4);
    if (fread(p, 4, (size_t)hdr[0] * hdr[1], fromPy) != (size_t)hdr[0] * hdr[1]) return NULL;
    *w = hdr[0]; *h = hdr[1];
    return p;
}
extern "C" int zelda_port_wrap_text(const char* utf8, int maxW, int px, int* offsets, int maxOut) {
    startPy();
    fprintf(toPy, "W\t%d\t%d\t%s\n", maxW, px, esc(utf8).c_str()); fflush(toPy);
    int n; if (fread(&n, 4, 1, fromPy) != 1) return 0;
    for (int i = 0; i < n; i++) { int v; if (fread(&v, 4, 1, fromPy) != 1) return 0; if (i < maxOut) offsets[i] = v; }
    return n < maxOut ? n : maxOut;
}

// ------------------------------------------------------------------ scripted input
// Event-driven script: every step waits for the engine to be in a given screen (mode) and for a few frames,
// so the result does not depend on wall-clock timings (logo duration, machine speed...).
struct Step { int kind; int arg; int len; std::string name; int waitMode; int delay; };   // 0 key, 1 esc, 2 dump, 3 nothing
static std::vector<Step> script;
static Uint8 gKeys[SDL_NUM_SCANCODES];
static std::string gScenario;
static int gStep = 0, gStepFrame = -1, gHold = 0;
static int gWaitMode = -1;
static bool gDumpNow = false;
static std::string gDumpName;
static int gMaxFrames = 6000;

static void WM(int m) { gWaitMode = m; }
static void KEY(SDL_Scancode sc, int delay = 12, int len = 6) { script.push_back({0, (int)sc, len, "", gWaitMode, delay}); gWaitMode = -1; }
static void ESC(int delay = 12) { script.push_back({1, 0, 0, "", gWaitMode, delay}); gWaitMode = -1; }
static void TAP(int lx, int ly, int delay = 12) { script.push_back({5, lx, ly, "", gWaitMode, delay}); gWaitMode = -1; }
static void UNTIL(int mode) { script.push_back({4, mode, 0, "", gWaitMode, 0}); gWaitMode = -1; }
static void DUMP(const char* n, int delay = 12) { script.push_back({2, 0, 0, n, gWaitMode, delay}); gWaitMode = -1; }

static void buildScript() {
    const char* sc = getenv("ZSCENARIO");
    gScenario = sc ? sc : "play";
    WM(2); KEY(SDL_SCANCODE_RETURN, 40);              // skip the logo
    if (gScenario == "ui") {
        WM(3); DUMP("01_title", 20); KEY(SDL_SCANCODE_RETURN);
        WM(4); DUMP("02_select", 25);
        KEY(SDL_SCANCODE_DOWN); KEY(SDL_SCANCODE_DOWN); KEY(SDL_SCANCODE_DOWN); DUMP("02b_select_row3");
        KEY(SDL_SCANCODE_RETURN);
        WM(6); DUMP("03_options", 25); KEY(SDL_SCANCODE_RIGHT); DUMP("04_options_port"); KEY(SDL_SCANCODE_RETURN);
        WM(23); DUMP("05_port_settings", 25);
        KEY(SDL_SCANCODE_RIGHT); KEY(SDL_SCANCODE_RIGHT); DUMP("06_lang_ru");          // auto -> English -> Russian
        KEY(SDL_SCANCODE_RIGHT); DUMP("07_lang_ar");                                   // -> Arabic
        KEY(SDL_SCANCODE_RIGHT);                                                       // -> auto
        KEY(SDL_SCANCODE_DOWN); KEY(SDL_SCANCODE_RIGHT);                               // touch controls off
        KEY(SDL_SCANCODE_DOWN); KEY(SDL_SCANCODE_LEFT); KEY(SDL_SCANCODE_LEFT);        // opacity 65%
        DUMP("08_settings_changed");
        for (int i = 0; i < 5; i++) KEY(SDL_SCANCODE_DOWN);
        DUMP("09_scrolled");
        KEY(SDL_SCANCODE_DOWN);                                                       // PORT CREDITS
        KEY(SDL_SCANCODE_RETURN);
        WM(25); DUMP("10_credits", 25); ESC();
        WM(23); DUMP("11_back_in_settings", 25);
        KEY(SDL_SCANCODE_UP); KEY(SDL_SCANCODE_UP);                                   // EDIT LAYOUT
        KEY(SDL_SCANCODE_RETURN);
        WM(24); DUMP("12_edit_layout", 25); ESC();
        WM(23); DUMP("13_after_edit", 25);
    } else if (gScenario == "touch") {       // direct touch on the menus (title, select, options, port settings)
        WM(3); DUMP("t01_title", 20);
        TAP(200, 150, 25);                                                 // anywhere else on the title = Enter
        WM(4); DUMP("t02_select", 25); TAP(80, 208, 10);                   // OPTIONS box
        WM(6); DUMP("t03_options", 25); TAP(140, 80, 10); DUMP("t03b_music_low", 15); TAP(240, 208, 10);   // music slider, then PORT
        WM(23); DUMP("t04_port", 25);
        TAP(250, 100, 10); TAP(250, 100, 20); DUMP("t05_touch_toggled_twice", 10);   // TOUCH CONTROLS row (right half)
        TAP(280, 136, 10); TAP(280, 136, 10); DUMP("t06_opacity_up", 20);            // BUTTON OPACITY: right half = more
        TAP(60, 172, 10); DUMP("t07_size_down", 20);                                  // BUTTON SIZE: left half = less
        for (int i = 0; i < 6; i++) KEY(SDL_SCANCODE_DOWN, 8, 3);      // cursor down to RETURN: the list scrolls
        DUMP("t08_scrolled", 20);
        TAP(160, 190, 10);                                                 // last visible row (RETURN)
        WM(6); DUMP("t09_back_in_options", 25);
    } else if (gScenario == "prompt") {       // Esc prompt "Already tired?" with touch selection
        WM(3); KEY(SDL_SCANCODE_RETURN);
        WM(4); KEY(SDL_SCANCODE_RETURN, 20);
        UNTIL(0);
        DUMP("p00_playing", 120); KEY(SDL_SCANCODE_RETURN, 10); DUMP("p00b_free", 60); ESC(10);
        DUMP("p01_prompt", 140);
        TAP(160, atoi(getenv("PY") ? getenv("PY") : "120"), 10);
        DUMP("p02_after_tap", 100);
    } else if (gScenario == "invmenu") {      // inventory menu: tap an item
        WM(3); KEY(SDL_SCANCODE_RETURN);
        WM(4); KEY(SDL_SCANCODE_RETURN, 20);
        UNTIL(0);
        DUMP("m00_playing", 120); KEY(SDL_SCANCODE_RETURN, 10); DUMP("m00b_free", 60); KEY(SDL_SCANCODE_RETURN, 10);
        DUMP("m01_menu", 90); TAP(40, 40, 10);
        DUMP("m02_after_tap", 90);
    } else if (gScenario == "intro") {       // long multi-line texts: the intro cut-scene pages
        WM(3); KEY(SDL_SCANCODE_RETURN);
        WM(4); KEY(SDL_SCANCODE_RETURN, 20);
        WM(8); DUMP("a_intro1", 160); KEY(SDL_SCANCODE_RETURN, 20); DUMP("b_intro2", 160);
        KEY(SDL_SCANCODE_RETURN, 20); DUMP("c_intro3", 160); KEY(SDL_SCANCODE_RETURN, 20); DUMP("d_intro4", 160);
    } else if (gScenario == "tr") {          // only walks to the title then to the play: used for dialogs
        WM(3); KEY(SDL_SCANCODE_RETURN);
        WM(4); KEY(SDL_SCANCODE_RETURN, 20);
        WM(8); for (int i = 0; i < 40; i++) KEY(SDL_SCANCODE_RETURN, 10);
        WM(0); DUMP("01_game_start", 60);
    } else {                                  // play: new game, first dialogs, status menu
        WM(3); KEY(SDL_SCANCODE_RETURN);
        WM(4); KEY(SDL_SCANCODE_RETURN, 20);
        UNTIL(0);                                       // intro cut-scene: Enter until gameplay starts
        DUMP("00_game_start", 5);
        DUMP("01_dialog_a", 60); KEY(SDL_SCANCODE_RETURN, 10);
        DUMP("02_dialog_b", 70); KEY(SDL_SCANCODE_RETURN, 10);
        DUMP("03_dialog_c", 70); KEY(SDL_SCANCODE_RETURN, 10);
        DUMP("04_after", 70); KEY(SDL_SCANCODE_RETURN, 20);
        DUMP("05_status_menu", 70);
    }
}

static void stepFrame(const Uint8** unused) {}

extern "C" const Uint8* SDL_GetKeyboardState(int* n) {
    if (n) *n = SDL_NUM_SCANCODES;
    memset(gKeys, 0, sizeof gKeys);
    if (gHold > 0) {                       // a key is being held for the current step
        gKeys[script[gStep].arg] = 1;
        if (--gHold == 0) { gStep++; gStepFrame = gFrame; }
        return gKeys;
    }
    if (gStep < (int)script.size()) {
        Step& st = script[gStep];
        if (gStepFrame < 0) gStepFrame = gFrame;
        bool modeOk = st.waitMode < 0 || gMode == st.waitMode;
        if (!modeOk) gStepFrame = gFrame;                     // delay counts from the moment the screen is reached
        else if (gFrame - gStepFrame >= st.delay) {
            if (st.kind == 0) { gHold = st.len; gKeys[st.arg] = 1; if (--gHold == 0) { gStep++; gStepFrame = gFrame; } }
            else if (st.kind == 1) {
                SDL_Event e; SDL_zero(e); e.type = SDL_KEYDOWN; e.key.keysym.sym = SDLK_ESCAPE; e.key.state = SDL_PRESSED;
                SDL_PushEvent(&e); gStep++; gStepFrame = gFrame;
            } else if (st.kind == 2) { gDumpNow = true; gDumpName = st.name; gStep++; gStepFrame = gFrame; }
            else if (st.kind == 5) {               // a tap from the touch layer, in game coordinates
                SDL_Event e; SDL_zero(e); e.type = SDL_USEREVENT; e.user.code = 1;
                e.user.data1 = (void*)(intptr_t)st.arg; e.user.data2 = (void*)(intptr_t)st.len;
                SDL_PushEvent(&e); gStep++; gStepFrame = gFrame;
            }
            else if (st.kind == 4) {
                if (gMode == st.arg) { gStep++; gStepFrame = gFrame; }
                else if ((gFrame / 10) % 2 == 0) gKeys[SDL_SCANCODE_RETURN] = 1;      // tap Enter
            }
            else { gStep++; gStepFrame = gFrame; }
        }
    }
    return gKeys;
}

extern "C" int SDL_UpdateTexture(SDL_Texture* t, const SDL_Rect* r, const void* pixels, int pitch) {
    typedef int (*fn)(SDL_Texture*, const SDL_Rect*, const void*, int);
    static fn real = (fn)dlsym(RTLD_NEXT, "SDL_UpdateTexture");
    gFrame++;
    if (gDumpNow) {
        gDumpNow = false;
        char n[96]; snprintf(n, sizeof n, "%s.bmp", gDumpName.c_str());
        SDL_Surface* s = SDL_CreateRGBSurfaceFrom((void*)pixels, 320, 240, 32, pitch, 0xFF0000, 0xFF00, 0xFF, 0);
        SDL_SaveBMP(s, n); SDL_FreeSurface(s);
    }
    if (gStep >= (int)script.size() || gFrame >= gMaxFrames) {
        if (gStep < (int)script.size()) fprintf(stderr, "harness: TIMEOUT at step %d\n", gStep);
        fprintf(stderr, "harness: done at frame %d (steps %d/%d)\n", gFrame, gStep, (int)script.size());
        fflush(stderr); _exit(gStep < (int)script.size() ? 2 : 0);
    }
    return real(t, r, pixels, pitch);
}

int main(int c, char** v) { buildScript(); return zelda_engine_main(c, v); }
