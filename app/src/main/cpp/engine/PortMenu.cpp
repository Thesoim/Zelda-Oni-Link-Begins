#include "PortMenu.h"
#include "Lang.h"
#include "Jeu.h"
#include "Texte.h"
#include "Audio.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>

PortSettings gPort = {0, 1, 75, 100, 1, 1};
PortMenu* gpPortMenu = NULL;

// ------------------------------------------------------------------------------ persistence
void PortSettingsLoad() {
    FILE* f = fopen("data/save/port.cfg", "rb");
    if (!f) return;
    char line[128];
    while (fgets(line, sizeof line, f)) {
        int v;
        if (sscanf(line, "lang=%d", &v) == 1) gPort.lang = v;
        else if (sscanf(line, "touch=%d", &v) == 1) gPort.touch = v;
        else if (sscanf(line, "alpha=%d", &v) == 1) gPort.alpha = v;
        else if (sscanf(line, "scale=%d", &v) == 1) gPort.scale = v;
        else if (sscanf(line, "haptics=%d", &v) == 1) gPort.haptics = v;
        else if (sscanf(line, "hidepad=%d", &v) == 1) gPort.hidePad = v;
    }
    fclose(f);
    if (gPort.lang < 0 || gPort.lang > 3) gPort.lang = 0;
    if (gPort.alpha < 20) gPort.alpha = 20;
    if (gPort.alpha > 100) gPort.alpha = 100;
    if (gPort.scale < 60) gPort.scale = 60;
    if (gPort.scale > 180) gPort.scale = 180;
}

void PortSettingsSave() {
    FILE* f = fopen("data/save/port.cfg", "wb");
    if (!f) return;
    fprintf(f, "lang=%d\ntouch=%d\nalpha=%d\nscale=%d\nhaptics=%d\nhidepad=%d\n",
            gPort.lang, gPort.touch, gPort.alpha, gPort.scale, gPort.haptics, gPort.hidePad);
    fclose(f);
}

void PortSettingsApply() {
    zelda_port_apply_settings(gPort.touch, gPort.alpha, gPort.scale, gPort.haptics, gPort.hidePad);
}

// ------------------------------------------------------------------------------ rows
enum { R_LANG, R_TOUCH, R_ALPHA, R_SIZE, R_HAPTIC, R_HIDEPAD, R_EDIT, R_RESET, R_CREDITS, R_BACK, N_ROWS };
static const char* ROW_LABEL[N_ROWS] = {
    "LANGUAGE", "TOUCH CONTROLS", "BUTTON OPACITY", "BUTTON SIZE", "VIBRATION",
    "HIDE WITH GAMEPAD", "EDIT LAYOUT", "RESET LAYOUT", "PORT CREDITS", "RETURN"
};
static const int VISIBLE_ROWS = 5;
static const int ROW_Y0 = 44, ROW_STEP = 36;

PortMenu::PortMenu(Jeu* jeu) : gpJeu(jeu), cursor(0), top(0) {
    imageCadre = IMG_Load("data/images/logos/cadres.png");
    imageCurseur = IMG_Load("data/images/logos/curseur.png");
    SDL_SetColorKey(imageCurseur, SDL_SRCCOLORKEY, SDL_MapRGB(imageCurseur->format, 0, 0, 255));
}

PortMenu::~PortMenu() {
    SDL_FreeSurface(imageCadre);
    SDL_FreeSurface(imageCurseur);
}

void PortMenu::enter() { cursor = 0; top = 0; }

void PortMenu::move(int d) {
    cursor += d;
    if (cursor < 0) cursor = N_ROWS - 1;
    if (cursor >= N_ROWS) cursor = 0;
    if (cursor < top) top = cursor;
    if (cursor >= top + VISIBLE_ROWS) top = cursor - VISIBLE_ROWS + 1;
}

static int stepClamp(int v, int d, int lo, int hi, int step) {
    v += d * step;
    return v < lo ? lo : (v > hi ? hi : v);
}

void PortMenu::change(int d) {
    switch (cursor) {
        case R_LANG :
            gPort.lang = (gPort.lang + d + 4) % 4;
            Lang::setSetting(gPort.lang);
            break;
        case R_TOUCH : gPort.touch = !gPort.touch; break;
        case R_ALPHA : gPort.alpha = stepClamp(gPort.alpha, d, 20, 100, 5); break;
        case R_SIZE : gPort.scale = stepClamp(gPort.scale, d, 60, 180, 10); break;
        case R_HAPTIC : gPort.haptics = !gPort.haptics; break;
        case R_HIDEPAD : gPort.hidePad = !gPort.hidePad; break;
        default : return;
    }
    PortSettingsSave();
    PortSettingsApply();
}

// A finger on the settings list: select the row and act on it. Left half of a value row = less, right half = more.
int PortMenu::tap(int lx, int ly) {
    if (ly < ROW_Y0) return 0;
    int i = (ly - ROW_Y0) / ROW_STEP, inRow = (ly - ROW_Y0) % ROW_STEP;
    if (i >= VISIBLE_ROWS || inRow >= 32 || lx < 16 || lx >= 304) return 0;
    int row = top + i;
    if (row >= N_ROWS) return 0;
    cursor = row;
    if (row >= R_EDIT) return activate();
    change(lx < 160 ? -1 : 1);
    return 0;
}

int PortMenu::activate() {
    switch (cursor) {
        case R_EDIT : zelda_port_edit_layout(1); return 24;
        case R_RESET : zelda_port_reset_layout(); return 0;
        case R_CREDITS : return 25;
        case R_BACK : PortSettingsSave(); return 6;
        default : change(1); return 0;
    }
}

// ------------------------------------------------------------------------------ drawing helpers
void PortMenu::background(SDL_Surface* dst) {
    SDL_Rect src; src.w = 16; src.h = 16; src.x = 16; src.y = 16;
    SDL_Rect r;
    for (int j = 0; j < 240; j += 16)
        for (int i = 0; i < 320; i += 16) { r.x = i; r.y = j; SDL_BlitSurface(imageCadre, &src, dst, &r); }
}

// Same frame as Generique::cadre(), on any surface.
void PortMenu::frame(SDL_Surface* dst, int x, int y, int w, int h) {
    SDL_Rect src; src.w = 16; src.h = 16;
    SDL_Rect r;
    for (int j = y + 16; j < y + h - 16; j += 16)
        for (int i = x + 16; i < x + w - 16; i += 16) {
            src.x = 16; src.y = 64; r.x = i; r.y = j; SDL_BlitSurface(imageCadre, &src, dst, &r); }
    for (int i = x + 16; i < x + w - 16; i += 16) {
        src.x = 16; src.y = 48; r.x = i; r.y = y; SDL_BlitSurface(imageCadre, &src, dst, &r);
        src.x = 16; src.y = 80; r.x = i; r.y = y + h - 16; SDL_BlitSurface(imageCadre, &src, dst, &r);
    }
    for (int j = y + 16; j < y + h - 16; j += 16) {
        src.x = 0; src.y = 64; r.x = x; r.y = j; SDL_BlitSurface(imageCadre, &src, dst, &r);
        src.x = 32; src.y = 64; r.x = x + w - 16; r.y = j; SDL_BlitSurface(imageCadre, &src, dst, &r);
    }
    src.x = 0;  src.y = 48; r.x = x;         r.y = y;         SDL_BlitSurface(imageCadre, &src, dst, &r);
    src.x = 32; src.y = 48; r.x = x + w - 16; r.y = y;         SDL_BlitSurface(imageCadre, &src, dst, &r);
    src.x = 0;  src.y = 80; r.x = x;         r.y = y + h - 16; SDL_BlitSurface(imageCadre, &src, dst, &r);
    src.x = 32; src.y = 80; r.x = x + w - 16; r.y = y + h - 16; SDL_BlitSurface(imageCadre, &src, dst, &r);
}

// Translated text with the game's font (English/Russian) or Android's text engine (Arabic).
void PortMenu::text(SDL_Surface* dst, const std::string& en, int x, int y, int align) {
    std::string t = Lang::tr(en);
    if (Lang::current() == Lang::AR && Lang::isArabic(t)) { Lang::arDraw(dst, t, x, y, align); return; }
    int w = (int)t.length() * 6;
    int sx = align == 1 ? x - w / 2 : (align == 2 ? x - w : x);
    gpJeu->getTexte()->afficheRaw(dst, t, sx, y);
}

// Plain Latin text, never translated (numbers, Telegram, version...).
void PortMenu::latin(SDL_Surface* dst, const std::string& s, int x, int y, int align) {
    int w = (int)s.length() * 6;
    int sx = align == 1 ? x - w / 2 : (align == 2 ? x - w : x);
    gpJeu->getTexte()->afficheRaw(dst, s, sx, y);
}

// Language names are always shown in their own language and script.
void PortMenu::langName(SDL_Surface* dst, int which, int x, int y, int align) {
    if (which == 1) latin(dst, "ENGLISH", x, y, align);
    else if (which == 2) {
        std::string ru = Lang::toCp1251("\xD0\xA0\xD0\xA3\xD0\xA1\xD0\xA1\xD0\x9A\xD0\x98\xD0\x99");   // RUSSKIY
        int w = (int)ru.length() * 6;
        gpJeu->getTexte()->afficheRu(dst, ru, align == 1 ? x - w / 2 : (align == 2 ? x - w : x), y);
    }
    else if (which == 3) Lang::arDraw(dst, "\xD8\xA7\xD9\x84\xD8\xB9\xD8\xB1\xD8\xA8\xD9\x8A\xD8\xA9", x, y, align);   // al-arabiya
    else text(dst, "AUTO", x, y, align);
}

std::string PortMenu::valueOf(int row) {
    char b[24];
    switch (row) {
        case R_TOUCH : return gPort.touch ? "ON" : "OFF";
        case R_HAPTIC : return gPort.haptics ? "ON" : "OFF";
        case R_HIDEPAD : return gPort.hidePad ? "ON" : "OFF";
        case R_ALPHA : snprintf(b, sizeof b, ">%d%%<", gPort.alpha); return b;
        case R_SIZE : snprintf(b, sizeof b, ">%d%%<", gPort.scale); return b;
        default : return "";
    }
}

// ------------------------------------------------------------------------------ screens
void PortMenu::drawSettings(SDL_Surface* dst) {
    bool rtl = Lang::isRTL();
    background(dst);
    frame(dst, 16, 6, 288, 32);
    text(dst, "PORT SETTINGS", 160, 14, 1);

    for (int i = 0; i < VISIBLE_ROWS; i++) {
        int row = top + i;
        if (row >= N_ROWS) break;
        int y = ROW_Y0 + ROW_STEP * i;
        frame(dst, 16, y, 288, 32);
        bool action = row >= R_EDIT;
        int ty = y + 8;
        if (action) {
            text(dst, ROW_LABEL[row], 160, ty, 1);
            continue;
        }
        text(dst, ROW_LABEL[row], rtl ? 288 : 60, ty, rtl ? 2 : 0);
        int vx = rtl ? 44 : 286, va = rtl ? 0 : 2;
        if (row == R_LANG) langName(dst, gPort.lang, vx, ty, va);
        else if (row == R_TOUCH || row == R_HAPTIC || row == R_HIDEPAD) text(dst, valueOf(row), vx, ty, va);
        else latin(dst, valueOf(row), vx, ty, va);
    }

    // cursor, as in the game's other menus
    SDL_Rect src; src.h = 21; src.w = 16; src.x = 0; src.y = 0;
    SDL_Rect r; r.x = rtl ? 278 : 26; r.y = ROW_Y0 + ROW_STEP * (cursor - top) + 5;
    SDL_BlitSurface(imageCurseur, &src, dst, &r);

    // scroll bar
    SDL_Rect track = {309, ROW_Y0, 4, ROW_STEP * VISIBLE_ROWS - 4};
    SDL_FillRect(dst, &track, SDL_MapRGB(dst->format, 0, 0, 112));
    SDL_Rect thumb = {309, ROW_Y0 + (track.h * top) / N_ROWS, 4, (track.h * VISIBLE_ROWS) / N_ROWS};
    SDL_FillRect(dst, &thumb, SDL_MapRGB(dst->format, 248, 248, 248));
}

void PortMenu::drawEdit(SDL_Surface* dst) {
    background(dst);
    frame(dst, 24, 12, 272, 112);
    text(dst, "EDIT LAYOUT", 160, 28, 1);
    text(dst, "Drag a button to move it.", 160, 54, 1);
    text(dst, "Pinch with two fingers to resize it.", 160, 72, 1);
    text(dst, "Press BACK when you are done.", 160, 90, 1);
}

void PortMenu::drawCredits(SDL_Surface* dst) {
    background(dst);
    frame(dst, 8, 6, 304, 228);
    text(dst, "PORT CREDITS", 160, 20, 1);
    latin(dst, "Zelda: Oni Link Begins", 160, 44, 1);
    static const char* L[] = {
        "Original game by the Zelda ROTH team", "Programming: Vincent Jouillat",
        "Script and translation: Lobaluz", "Graphics: Harvestland", "Illustrations: Raiden",
        "Linux handheld port: Tekkenfede", "Android port: The Soim",
        "Russian and Arabic translation: The Soim", "Powered by SDL2"
    };
    for (int i = 0; i < 9; i++) text(dst, L[i], 160, 66 + 18 * i, 1);
}

