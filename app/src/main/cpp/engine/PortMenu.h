// Android-port screens drawn with the game's own assets (frames, cursor, bitmap font):
// Port Settings (mode 23), Edit Layout (mode 24), and Port Credits (mode 25).
#ifndef __PORTMENU_H__
#define __PORTMENU_H__

#include <string>
#include "PortSDL.h"

class Jeu;


struct PortSettings {
    int lang;          // 0 auto, 1 English, 2 Russian, 3 Arabic
    int touch;         // touch controls on/off
    int alpha;         // button opacity, percent (20..100, step 5)
    int scale;         // button size, percent (60..180, step 10)
    int haptics;
    int hidePad;       // hide the touch buttons when a gamepad is used
};
extern PortSettings gPort;
void PortSettingsLoad();
void PortSettingsSave();
void PortSettingsApply();          // pushes the values to the Android layer

class PortMenu {
    public :
        PortMenu(Jeu* jeu);
        ~PortMenu();
        void enter();                           // opens the settings list
        void move(int d);
        void change(int d);
        int activate();                         // returns the next engine mode (0 = stay)
        int tap(int lx, int ly);                // touch on the settings list; returns the next engine mode (0 = stay)
        void drawSettings(SDL_Surface* dst);
        void drawEdit(SDL_Surface* dst);
        void drawCredits(SDL_Surface* dst);
    private :
        void background(SDL_Surface* dst);
        void frame(SDL_Surface* dst, int x, int y, int w, int h);
        void text(SDL_Surface* dst, const std::string& en, int x, int y, int align);
        void latin(SDL_Surface* dst, const std::string& s, int x, int y, int align);
        void langName(SDL_Surface* dst, int which, int x, int y, int align);
        std::string valueOf(int row);
        Jeu* gpJeu;
        int cursor;
        int top;
        SDL_Surface* imageCadre;
        SDL_Surface* imageCurseur;
};

extern PortMenu* gpPortMenu;

#endif
