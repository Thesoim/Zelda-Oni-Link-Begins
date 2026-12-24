#include "Lang.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <unordered_map>

static int gSetting = 0;
static int gCurrent = Lang::EN;
static std::unordered_map<std::string, std::string> gTable;
static int gTableLang = -1;
static std::unordered_map<std::string, SDL_Surface*> gArCache;

// ------------------------------------------------------------------------------------ UTF-8
static bool nextCp(const std::string& s, size_t& i, unsigned& cp) {
    if (i >= s.size()) return false;
    unsigned char c = (unsigned char)s[i];
    int n = 0;
    if (c < 0x80) { cp = c; n = 1; }
    else if ((c & 0xE0) == 0xC0) { cp = c & 0x1F; n = 2; }
    else if ((c & 0xF0) == 0xE0) { cp = c & 0x0F; n = 3; }
    else if ((c & 0xF8) == 0xF0) { cp = c & 0x07; n = 4; }
    else { cp = c; n = 1; }                       // not UTF-8: keep the byte
    if (i + n > s.size()) { cp = c; n = 1; }
    else for (int k = 1; k < n; k++) cp = (cp << 6) | ((unsigned char)s[i + k] & 0x3F);
    i += n;
    return true;
}

int Lang::cpCount(const std::string& s) {
    int n = 0;
    for (size_t i = 0; i < s.size(); i++) if (((unsigned char)s[i] & 0xC0) != 0x80) n++;
    return n;
}

bool Lang::isArabic(const std::string& s) {
    size_t i = 0; unsigned cp;
    while (nextCp(s, i, cp)) if (cp >= 0x0600 && cp <= 0x06FF) return true;
    return false;
}

std::string Lang::toCp1251(const std::string& s) {
    std::string out;
    size_t i = 0; unsigned cp;
    while (nextCp(s, i, cp)) {
        if (cp < 0x80) out += (char)cp;
        else if (cp >= 0x410 && cp <= 0x44F) out += (char)(0xC0 + (cp - 0x410));
        else if (cp == 0x401) out += (char)0xA8;
        else if (cp == 0x451) out += (char)0xB8;
        else out += '?';
    }
    return out;
}

// Keys are stored in the .tsv as UTF-8 of the original Latin-1 text: bring them back to bytes.
static std::string toLatin1(const std::string& s) {
    std::string out;
    size_t i = 0; unsigned cp;
    while (nextCp(s, i, cp)) out += (char)(cp < 256 ? cp : '?');
    return out;
}

// ------------------------------------------------------------------------------------ language
void Lang::load() {
    if (gTableLang == gCurrent) return;
    gTable.clear();
    gTableLang = gCurrent;
    if (gCurrent == EN) return;
    FILE* f = fopen(gCurrent == RU ? "data/lang/ru.tsv" : "data/lang/ar.tsv", "rb");
    if (!f) {
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "language table not found");
        return;
    }
    std::string line;
    char buf[8192];
    while (fgets(buf, sizeof buf, f)) {
        line = buf;
        while (!line.empty() && (line.back() == '\n' || line.back() == '\r')) line.pop_back();
        size_t tab = line.find('\t');
        if (tab == std::string::npos) continue;
        std::string key = toLatin1(line.substr(0, tab));
        std::string val = line.substr(tab + 1);
        gTable[key] = (gCurrent == RU) ? toCp1251(val) : val;
    }
    fclose(f);
}

static int detectSystemLanguage() {
    SDL_Locale* loc = SDL_GetPreferredLocales();
    int result = Lang::EN;
    if (loc) {
        for (SDL_Locale* l = loc; l->language; l++) {          // first supported language wins
            if (!strcmp(l->language, "ru")) { result = Lang::RU; break; }
            if (!strcmp(l->language, "ar")) { result = Lang::AR; break; }
            if (!strcmp(l->language, "en")) { result = Lang::EN; break; }
        }
        SDL_free(loc);
    }
    return result;
}

void Lang::setSetting(int setting) {
    gSetting = (setting < 0 || setting > 3) ? 0 : setting;
    switch (gSetting) {
        case 1 : gCurrent = EN; break;
        case 2 : gCurrent = RU; break;
        case 3 : gCurrent = AR; break;
        default : gCurrent = detectSystemLanguage(); break;
    }
    load();
}

void Lang::init(int setting) { setSetting(setting); }
int Lang::setting() { return gSetting; }
int Lang::current() { return gCurrent; }
bool Lang::isRTL() { return gCurrent == AR; }

std::string Lang::tr(const std::string& en) {
    if (gCurrent == EN) return en;
    std::unordered_map<std::string, std::string>::const_iterator it = gTable.find(en);
    return it == gTable.end() ? en : it->second;
}

// ------------------------------------------------------------------------------------ Arabic
static const int AR_PX = 12;           // font size at game resolution (the game's own font is 12 px tall)

SDL_Surface* Lang::arLine(const std::string& t) {
    std::unordered_map<std::string, SDL_Surface*>::iterator it = gArCache.find(t);
    if (it != gArCache.end()) return it->second;
    if (gArCache.size() > 500) {
        for (it = gArCache.begin(); it != gArCache.end(); ++it) if (it->second) SDL_FreeSurface(it->second);
        gArCache.clear();
    }
    int w = 0, h = 0;
    unsigned int* px = zelda_port_render_text(t.c_str(), AR_PX, &w, &h);
    SDL_Surface* s = NULL;
    if (px && w > 0 && h > 0) {
        s = SDL_CreateRGBSurfaceWithFormat(0, w, h, 32, SDL_PIXELFORMAT_ARGB8888);
        if (s) {
            for (int y = 0; y < h; y++)
                memcpy((Uint8*)s->pixels + y * s->pitch, px + y * w, (size_t)w * 4);
            SDL_SetSurfaceBlendMode(s, SDL_BLENDMODE_BLEND);
        }
    }
    free(px);
    gArCache[t] = s;
    return s;
}

int Lang::arWidth(const std::string& t) {
    SDL_Surface* s = arLine(t);
    return s ? s->w : 0;
}

static int utf16ToByteOffset(const std::string& s, int u16) {
    size_t i = 0; unsigned cp; int units = 0;
    while (units < u16) {
        size_t before = i;
        if (!nextCp(s, i, cp)) return (int)s.size();
        (void)before;
        units += (cp > 0xFFFF) ? 2 : 1;
    }
    return (int)i;
}

std::vector<std::string> Lang::arWrap(const std::string& t, int maxW) {
    std::vector<std::string> lines;
    int offs[64];
    int n = zelda_port_wrap_text(t.c_str(), maxW, AR_PX, offs, 64);
    if (n <= 0) { lines.push_back(t); return lines; }
    for (int i = 0; i < n; i++) {
        int a = utf16ToByteOffset(t, offs[i]);
        int b = (i + 1 < n) ? utf16ToByteOffset(t, offs[i + 1]) : (int)t.size();
        std::string l = t.substr(a, b - a);
        while (!l.empty() && (l.back() == '\n' || l.back() == ' ')) l.pop_back();
        lines.push_back(l);
    }
    return lines;
}

void Lang::arDraw(SDL_Surface* dst, const std::string& t, int x, int y, int align) {
    SDL_Surface* s = arLine(t);
    if (!s) return;
    SDL_Rect r;
    r.w = s->w; r.h = s->h;
    r.y = y - 1;
    r.x = (align == 1) ? x - s->w / 2 : (align == 2 ? x - s->w : x);
    SDL_BlitSurface(s, NULL, dst, &r);
}
