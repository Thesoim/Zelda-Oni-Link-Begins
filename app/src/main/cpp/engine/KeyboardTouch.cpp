// Direct touch on the game's own menus and choices (instead of steering a cursor with a stick).
// The Android layer sends every tap outside gameplay as game coordinates (320x240); this decides what it hits.
#include "Keyboard.h"
#include "Jeu.h"
#include "Joueur.h"
#include "Texte.h"
#include "Audio.h"
#include "Generique.h"
#include "PortMenu.h"
#include "Lang.h"

void Keyboard::pressVirtual(int sc, int frames) {
    if (sc >= 0 && sc < SDL_NUM_SCANCODES) vkFrames[sc] = frames;
}

static bool inRect(int x, int y, int rx, int ry, int rw, int rh) {
    return x >= rx && x < rx + rw && y >= ry && y < ry + rh;
}

void Keyboard::onTap(int lx, int ly) {
    switch (mode) {
        case 0 : {                                           // in-game: inventory menu, dialogues, choices
            Joueur* j = gpJeu->getJoueur();
            if (gpJeu->getMenu()) {
                // inventory grid: 3 columns x 4 rows of 32 px cells starting at (24,24); tap = pick that item and close
                if (j && !j->getOni() && lx >= 24 && ly >= 24) {
                    int col = (lx - 24) / 32, row = (ly - 24) / 32;
                    if (col < 3 && row < 4) { j->setObjet(row * 3 + col); gpJeu->getAudio()->playSound(3); }
                }
                pressVirtual(SDL_SCANCODE_RETURN);
                return;
            }
            if (gpJeu->getText()) {
                Texte* t = gpJeu->getTexte();
                if (t->isChoice() && t->isFinished()) {
                    int target = t->choiceAt(lx, ly);       // the option under the finger, -1 elsewhere
                    if (target >= 0) {
                        if (target != t->getId()) { t->changeId(target); gpJeu->getAudio()->playSound(3); }
                        pressVirtual(SDL_SCANCODE_RETURN);
                    }
                    return;
                }
                pressVirtual(SDL_SCANCODE_RETURN);           // plain text: next page / fast-forward
                return;
            }
            pressVirtual(SDL_SCANCODE_RETURN);
            return;
        }
        case 4 :                                             // player select
            for (int i = 0; i < 3; i++)
                if (inRect(lx, ly, 16, 48 + 48 * i, 288, 32)) {
                    ligne = i; colonne = 0; pressVirtual(SDL_SCANCODE_RETURN); return;
                }
            if (inRect(lx, ly, 16, 192, 136, 32)) { ligne = 3; colonne = 0; pressVirtual(SDL_SCANCODE_RETURN); }
            else if (inRect(lx, ly, 168, 192, 136, 32)) { ligne = 3; colonne = 1; pressVirtual(SDL_SCANCODE_RETURN); }
            return;
        case 6 :                                             // options
            if (inRect(lx, ly, 16, 64, 288, 32) || inRect(lx, ly, 16, 128, 288, 32)) {
                bool music = ly < 112;
                ligneOption = music ? 0 : 1;
                int step = (lx - 136 + 8) / 16;              // slider positions 0..8 at x = 136 + 16 * step
                if (step < 0) step = 0;
                if (step > 8) step = 8;
                if (music) { volume = step * 8; gpJeu->getAudio()->setVolume(volume); }
                else { volson = step * 8; gpJeu->getAudio()->setVolson(volson); }
                gpJeu->getAudio()->playSound(3);
                return;
            }
            if (inRect(lx, ly, 16, 192, 136, 32)) { ligneOption = 2; colOption = 0; pressVirtual(SDL_SCANCODE_RETURN); }
            else if (inRect(lx, ly, 168, 192, 136, 32)) { ligneOption = 2; colOption = 1; pressVirtual(SDL_SCANCODE_RETURN); }
            return;
        case 7 :                                             // load / erase / cancel
            if (inRect(lx, ly, 104, 90, 112, 66)) { ligneVal = (ly - 90) / 20; if (ligneVal > 2) ligneVal = 2; pressVirtual(SDL_SCANCODE_RETURN); }
            return;
        case 16 :                                            // erase? yes / no
            if (inRect(lx, ly, 104, 110, 112, 44)) { ligneVal = (ly - 110) / 20 > 0 ? 1 : 0; pressVirtual(SDL_SCANCODE_RETURN); }
            return;
        case 15 :                                            // records
            for (int i = 0; i < 3; i++)
                if (inRect(lx, ly, 16, 48 + 48 * i, 288, 32)) {
                    ligneRecord = i; colonneRecord = 0; pressVirtual(SDL_SCANCODE_RETURN); return;
                }
            if (inRect(lx, ly, 16, 192, 136, 32)) { ligneRecord = 3; colonneRecord = 0; pressVirtual(SDL_SCANCODE_RETURN); }
            else if (inRect(lx, ly, 168, 192, 136, 32)) { ligneRecord = 3; colonneRecord = 1; pressVirtual(SDL_SCANCODE_RETURN); }
            return;
        case 23 : {                                          // port settings
            int next = gpPortMenu->tap(lx, ly);
            if (next == 6) {
                mode = 6; ligneOption = 2; colOption = 1;
                gpJeu->getGenerique()->initOption();
                gpJeu->getAudio()->playSound(2);
            } else if (next) {
                mode = next;
                gpJeu->getAudio()->playSound(1);
            }
            return;
        }
        case 24 :                                            // edit layout: handled by the Android layer
            return;
        default :                                            // title, intro, map, help, ranks...: tap = Enter
            pressVirtual(SDL_SCANCODE_RETURN);
            return;
    }
}
