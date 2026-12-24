/*

    Zelda Oni Link Begins

    Copyright (C) 2006-2008  Vincent Jouillat

    Please send bugreports with examples or suggestions to www.zeldaroth.fr

*/

#ifndef __TEXTE_H__
#define __TEXTE_H__

#include <string>
#include <vector>

class Jeu;

class Texte {
    public :
        Texte(Jeu* jeu);
        ~Texte();
        void draw(SDL_Surface* gpScreen);
        void setTexte(int idTxt, int vx, int vy, int vw, int vh, bool cadr, bool defil, int vit=30);
        bool suite();
        void affiche(SDL_Surface* gpScreen, std::string s, int a, int b);   // translated (game strings)
        void afficheRaw(SDL_Surface* gpScreen, std::string s, int a, int b); // exactly these bytes
        void afficheRu(SDL_Surface* gpScreen, std::string cp1251, int a, int b); // Cyrillic whatever the language
        bool isFinished();
        bool isChoice();                         // the current text offers options (yes/no, lists...)
        int choiceAt(int lx, int ly);            // id of the option under (lx,ly), -1 if none
        int lineCount();
        void changeId(int i);
        int getId();
    private :
        bool hasNext();
        void drawCadre(SDL_Surface* gpScreen);
        void chercheText();
        void localize();
        void decoupeAr();
        void drawAr(SDL_Surface* gpScreen);
        void decoupeText();
        int tailleMot(int deb);
        void afficheLettre(SDL_Surface* gpScreen, char c, int vx, int vy);
        
        Jeu* gpJeu;
        int vitesse; // millisecondes entre 2 lettres
        int av; //avancement du défilement
        int x;
        int y;
        int w;
        int h;
        int id;
        int idsuiv;
        bool def; //si le texte doit défiler
        bool cadre; //si on doit dessiner un cadre
        std::string texte;
        std::string buffer;
        Uint32 lastAnimTime;
        SDL_Surface* imageFont;
        SDL_Surface* imageCoeur;
        SDL_Surface* imageFontRu;       // Cyrillic glyphs (data/images/texte/font_ru.png)
        bool forceRu;
        bool heartIcon;                 // the "piece of heart" picture belongs to the first page of text id 3
        bool arMode;                    // current page is Arabic (drawn with the Android text engine)
        std::vector<std::string> arLines;
        std::vector<int> arStart;
};

#endif  // Texte.h
