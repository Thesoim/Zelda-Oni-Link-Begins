#pragma once
#include <SDL.h>
// Test stub: only the calls the engine uses, all no-ops.
struct Mix_Chunk { int dummy; };
struct Mix_Music { int dummy; };
#define MIX_INIT_OGG 0x10
static inline int Mix_Init(int) { return 0; }
static inline int Mix_OpenAudio(int,Uint16,int,int) { return 0; }
static inline int Mix_VolumeMusic(int v) { return v; }
static inline int Mix_VolumeChunk(Mix_Chunk*,int) { return 0; }
static inline Mix_Chunk* Mix_LoadWAV(const char*) { static Mix_Chunk c; return &c; }
static inline Mix_Music* Mix_LoadMUS(const char*) { static Mix_Music m; return &m; }
static inline void Mix_FreeChunk(Mix_Chunk*) {}
static inline void Mix_FreeMusic(Mix_Music*) {}
static inline void Mix_PauseMusic() {}
static inline int Mix_HaltMusic() { return 0; }
static inline void Mix_CloseAudio() {}
static inline int Mix_PlayChannel(int,Mix_Chunk*,int) { return 0; }
static inline int Mix_PlayMusic(Mix_Music*,int) { return 0; }
#define Mix_GetError SDL_GetError
