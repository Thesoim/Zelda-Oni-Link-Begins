/*

    Zelda Oni Link Begins

    Copyright (C) 2006-2008  Vincent Jouillat

    Please send bugreports with examples or suggestions to www.zeldaroth.fr

*/

#include "PortMenu.h"
#include "Lang.h"
#include "PortSDL.h"

#include <iostream>
#include <cstdlib>
#include <ctime>

#include "Keyboard.h"
#include "Generique.h"

SDL_Surface* init() {             // initialise SDL
    if(SDL_Init(SDL_INIT_VIDEO) == -1) {
        printf("Could not load SDL : %s\n", SDL_GetError());
        exit(-1);
    }
    atexit(SDL_Quit);
    return PortInitVideo();      // window + renderer, returns the 320x240 back buffer
}

// Renamed from main(): the Android glue (SDL_main) sets the working directory and calls this.
int zelda_engine_main(int argc, char** argv) {
    if (argc && argv); //pour éviter un warning.....
    
    std::srand(std::time(NULL));
    
    SDL_Rect src;
    SDL_Rect dst;
    src.w=640; src.h=480; src.y=0;src.x=0;dst.x=0; dst.y=0;
    
    SDL_Surface* gpScreen = NULL;
    
    int mode = 2; //mode=0;
    
    PortSettingsLoad();                       // language + touch settings (data/save/port.cfg)
    Lang::init(gPort.lang);
    zelda_port_crumb("engine: SDL_Init + video");
    gpScreen = init();
    zelda_port_crumb("engine: video ready, loading audio");
    SDL_Surface* gpScreen2 = gpScreen;   // the game draws everything into the 320x240 back buffer
    
    Audio* gpAudio = new Audio();
    zelda_port_crumb("engine: audio ready, loading game objects");
    Jeu* gpJeu = new Jeu(gpAudio);
    zelda_port_crumb("engine: Jeu ready, loading map/encyclopedia");
    Carte* gpCarte = new Carte(gpJeu);
    Encyclopedie* gpEncyclopedie = new Encyclopedie(gpJeu);
    gpPortMenu = new PortMenu(gpJeu);
    PortSettingsApply();
    zelda_port_crumb("engine: Carte/Encyclopedie ready, keyboard + intro");
    Keyboard* gpKeyboard = new Keyboard(gpJeu, gpCarte, gpEncyclopedie, gpScreen, mode);
    gpJeu->setKeyboard(gpKeyboard);
    Generique* gpGenerique = new Generique(gpJeu);
    gpJeu->setGenerique(gpGenerique);
    gpGenerique->initLogo();
    zelda_port_crumb("engine: starting main loop");
    
    //gpJeu->init(0);
    
    bool gLoop = true;
    
    Uint32 lastAnimTime = SDL_GetTicks();
    
    while (gLoop) {
        
        if (gpKeyboard->gererClavier() == -1) {gLoop = false;}
        
        switch (gpKeyboard->getMode()) {
            case 0 : //jeu normal
                gpJeu->draw(gpScreen2); break;
            case 1 : //disclamer
            case 2 : //logo
            case 3 : //titre
            case 14 : //générique score
            case 17 : //menu d'aide 1
            case 18 : //menu d'aide 2
                gpGenerique->draw(gpScreen2); break;
            case 4 : //selection
                gpGenerique->drawSelection(gpScreen2, gpKeyboard->getLigne(), 
                    gpKeyboard->getColonne()); break;
            case 6 : //options
                gpGenerique->drawOption(gpScreen2, gpKeyboard->getLigneOption(),
                gpKeyboard->getVolume()/8, gpKeyboard->getVolson()/8, gpKeyboard->getColOption()); break;
            case 23 : gpPortMenu->drawSettings(gpScreen2); break;
            case 24 : gpPortMenu->drawEdit(gpScreen2); break;
            case 25 : gpPortMenu->drawCredits(gpScreen2); break;
            case 7 : //charger partie
                gpGenerique->drawCharger(gpScreen2, gpKeyboard->getLigne(), 
                    gpKeyboard->getLigneVal()); break;
            case 8 : //générique intro
                gpGenerique->drawIntro(gpScreen2, gpKeyboard->getIntro()); break;
            case 9 : //effacer partie
                gpGenerique->drawEffacerSave(gpScreen2, gpKeyboard->getLigne(), 
                    gpKeyboard->getLigneVal()); break;
            case 10 : //générique début chez link
                gpGenerique->drawDebut(gpScreen2); break;
            case 11 : //générique fin
                gpGenerique->drawFin(gpScreen2); break;
            case 12 : //carte
            case 22 : //carte téléportation
                gpCarte->draw(gpScreen2); break;
            case 13 : //encyclopédie des monstres
                gpEncyclopedie->draw(gpScreen2); break;
            case 15 : //records
            case 19 : //rang 100%
            case 20 : //rang ultime
            case 21 : //rang de rapidité
                gpGenerique->drawRecord(gpScreen2, gpKeyboard->getLigneRecord(),
                    gpKeyboard->getColonneRecord()); break;
            case 16 : //effacer record
                gpGenerique->drawEffacer(gpScreen2, gpKeyboard->getLigneVal()); break;
            default : break;
        }
        
        PortPresent(gpScreen2);

        // Tell the Android layer which touch controls make sense (menus vs. gameplay).
        {
            static int lastMode = -1, lastUi = -1;
            int mode = gpKeyboard->getMode();
            int ui = (mode == 0) ? 1 : 0;
            // an open menu, a dialogue / choice, or the death screen is not "playing": the buttons fade out
            if (ui && (gpJeu->getMenu() || gpJeu->getText() || gpJeu->getJoueur()->getTypeAnim() == MORT)) ui = 0;
            if (mode != lastMode || ui != lastUi) {
                if (mode != lastMode) zelda_port_crumb(mode == 0 ? "engine: gameplay" : "engine: menus/title");
                lastMode = mode; lastUi = ui;
                zelda_port_set_ui_mode(ui, mode);
            }
        }
        
        if (SDL_GetTicks() < lastAnimTime + 20) SDL_Delay(lastAnimTime+20-SDL_GetTicks());
        lastAnimTime = SDL_GetTicks();
    
    }
    
    
    delete gpEncyclopedie;
    delete gpGenerique;
    delete gpKeyboard;
    delete gpCarte;
    delete gpJeu;
    delete gpAudio;
    
    PortShutdownVideo();
    SDL_Quit();
    exit(0);
    
    return 0;
}
