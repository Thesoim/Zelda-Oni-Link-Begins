/*

    Zelda Oni Link Begins

    Copyright (C) 2006-2008  Vincent Jouillat

    Please send bugreports with examples or suggestions to www.zeldaroth.fr

*/

#ifndef __KEYBOARD_H__
#define __KEYBOARD_H__

#include "Carte.h"
#include "Encyclopedie.h"

class Keyboard {
    public :
        Keyboard(Jeu* jeu, Carte* carte, Encyclopedie* encycl, SDL_Surface* screen, int m);
        int gererClavier();
        int getMode();
        void setMode(int i);
        int getLigne();
        int getColonne();
        int getSave(int i);
        void setSave(int i, int val);
        int getLigneOption();
        int getColOption();
        void onTap(int lx, int ly);               // a tap outside gameplay, in game coordinates (320x240)
        void pressVirtual(int scancode, int frames = 3);
        int getVolume();
        int getVolson();
        int getLigneRecord();
        int getColonneRecord();
        int getTemps();
        void setTemps(int t);
        int getRang(int i);
        void setRang(int i);
        int getLigneVal();
        int getIntro();
        int getTelep();
        void setTelep(int i);
        void saveP();
        Carte* getCarte();
    private :
        void loadP();
        void loadOldP();
        int pollKey(SDL_Event event);
        void pollKeys(const Uint8* keys);
        void toggleFullScreen();
    public :
        void autoSave();
    private :
        
        Jeu* gpJeu;
        Carte* gpCarte;
        Encyclopedie* gpEncyclopedie;
        int mode;
        int gFullScreen;
        SDL_Surface* gpScreen;
        int tmp;
        int tmpx;
        int tmpc;
        int tmpw;
        int tmpt;
        int tmpp;
        int tmpm;
        int tmpo;
        int tmptp;
        int ligne;
        int colonne;
        int save[3];
        int ligneOption;
        int colOption;
        int vkFrames[SDL_NUM_SCANCODES];          // virtual key presses (touch), counted in frames
        Uint8 vkeys[SDL_NUM_SCANCODES];
        int volume;
        int volson;
        int ligneRecord;
        int colonneRecord;
        int temps;
        int rang[6];
        int ligneVal;
        int intro;
        int telep;
        SDL_Event event;
        const Uint8* keys;
        
};

#endif  // Keyboard.h
