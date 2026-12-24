// Language support: English (original), Russian (CP1251 bitmap font) and Arabic (Android text engine).
#ifndef __LANG_H__
#define __LANG_H__

#include <string>
#include <vector>
#include "PortSDL.h"

class Lang {
    public :
        enum { EN = 0, RU = 1, AR = 2 };
        // setting: 0 = automatic (phone language), 1 = English, 2 = Russian, 3 = Arabic
        static void init(int setting);
        static void setSetting(int setting);
        static int setting();
        static int current();                       // EN / RU / AR actually in use
        static bool isRTL();
        // Translation of an exact English string of the original game; returns it unchanged if unknown.
        // Russian results are CP1251 bytes (drawn with font_ru.png), Arabic results are UTF-8.
        static std::string tr(const std::string& en);
        // True if s is UTF-8 text containing Arabic letters.
        static bool isArabic(const std::string& s);
        // UTF-8 -> CP1251 bytes used by the Russian bitmap font (unsupported characters become '?').
        static std::string toCp1251(const std::string& utf8);
        static int cpCount(const std::string& utf8);

        // ---- Arabic drawing at game resolution ------------------------------------------------
        static SDL_Surface* arLine(const std::string& utf8);          // cached, owned by Lang
        static std::vector<std::string> arWrap(const std::string& utf8, int maxW);
        // align: 0 = x is the left edge, 1 = centred on x, 2 = x is the right edge
        static void arDraw(SDL_Surface* dst, const std::string& utf8, int x, int y, int align);
        static int arWidth(const std::string& utf8);
    private :
        static void load();
};

#endif
