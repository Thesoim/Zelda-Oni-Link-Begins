// Android entry glue for Zelda: Oni Link Begins.
//
//  * SDLActivity looks up `SDL_main` inside libmain.so.
//  * The game's own main() is zelda_engine_main() (engine/main.cpp).
//  * The game reads all its data with relative paths ("data/..."). SDL on Android resolves those
//    against the internal-storage root, which is where LauncherActivity extracts the data;
//    we also chdir() there so fopen/ofstream (savegames in data/save) use the same folder.

#include <SDL.h>
#include <jni.h>
#include <unistd.h>
#include <sys/stat.h>
#include <android/log.h>
#include <string>
#include <stdlib.h>
#include <stdint.h>
#include "crash_handler.h"
#include "PortSDL.h"   // declarations of the bridge functions below

#define LOG_TAG "ZeldaOLB"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO,  LOG_TAG, __VA_ARGS__)
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, LOG_TAG, __VA_ARGS__)

int zelda_engine_main(int argc, char** argv);   // engine/main.cpp

// Files that must be reachable through SDL_RWFromFile() (the loader behind IMG_Load, Mix_LoadWAV,
// Mix_LoadMUS, SDL_LoadBMP). If one is not, the game cannot start: say so instead of crashing.
static bool selfCheck(std::string& missing)
{
    static const char* required[] = {
        "data/images/objet/objets.png", "data/images/logos/logo.png",
        "data/sound/text.ogg", "data/music/Titre.ogg", "data/map/carte1.map",
        "data/lang/ru.tsv", "data/lang/ar.tsv", "data/images/texte/font_ru.png", "data/images/port/telegram.png"
    };
    for (const char* f : required) {
        SDL_RWops* rw = SDL_RWFromFile(f, "rb");
        if (!rw) { missing = f; return false; }
        SDL_RWclose(rw);
    }
    return true;
}

extern "C" int SDL_main(int argc, char* argv[])
{
    // On Android SDL_RWFromFile() resolves relative paths against the internal-storage root
    // (SDL_AndroidGetInternalStoragePath()), NOT against the current directory. The game data is
    // extracted exactly there (see LauncherActivity), and we chdir() there for fopen/ofstream.
    const char* base = SDL_AndroidGetInternalStoragePath();
    if (!base) {
        LOGE("internal storage path unavailable");
        return 1;
    }
    std::string dir(base);
    zelda_crash_install((dir + "/crash.log").c_str());
    zelda_port_crumb("SDL_main started");
    mkdir((dir + "/data").c_str(), 0771);
    mkdir((dir + "/data/save").c_str(), 0771);

    if (chdir(dir.c_str()) != 0) {
        LOGE("chdir(%s) failed", dir.c_str());
        return 1;
    }
    LOGI("Working directory / data root: %s", dir.c_str());

    std::string missing;
    if (!selfCheck(missing)) {
        std::string msg = "Game data not found: " + missing + "\nData folder: " + dir +
                          "\n\nReinstall the app or clear its storage so the data is copied again.";
        LOGE("%s", msg.c_str());
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Zelda: Oni Link Begins", msg.c_str(), NULL);
        return 1;
    }

    zelda_port_crumb("data self-check passed");
    SDL_SetHint(SDL_HINT_ORIENTATIONS, "LandscapeLeft LandscapeRight");
    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "0");          // pixel-perfect scaling
    SDL_SetHint(SDL_HINT_ANDROID_TRAP_BACK_BUTTON, "1");      // Back is handled by ZeldaActivity
    SDL_SetHint(SDL_HINT_TOUCH_MOUSE_EVENTS, "0");

    return zelda_engine_main(argc, argv);
}

// ---------------------------------------------------------------------------
// Bridge to ZeldaActivity (Java). All of these run on the game thread, which SDL has attached to the JVM.
// ---------------------------------------------------------------------------
struct JniCtx {
    JNIEnv* env; jobject act; jclass cls;
    JniCtx() : env((JNIEnv*)SDL_AndroidGetJNIEnv()), act(NULL), cls(NULL) {
        if (env) act = (jobject)SDL_AndroidGetActivity();
        if (act) cls = env->GetObjectClass(act);
    }
    ~JniCtx() {
        if (!env) return;
        if (env->ExceptionCheck()) env->ExceptionClear();
        if (cls) env->DeleteLocalRef(cls);
        if (act) env->DeleteLocalRef(act);
    }
    bool ok() const { return env && act && cls; }
    jmethodID method(const char* name, const char* sig) {
        jmethodID m = env->GetMethodID(cls, name, sig);
        if (!m && env->ExceptionCheck()) env->ExceptionClear();
        return m;
    }
};

// ui = 1 during actual gameplay (touch buttons visible); mode = the engine's own screen number.
extern "C" void zelda_port_set_ui_mode(int ui, int mode)
{
    JniCtx j; if (!j.ok()) return;
    jmethodID m = j.method("setUiMode", "(II)V");
    if (m) j.env->CallVoidMethod(j.act, m, (jint)ui, (jint)mode);
}

extern "C" void zelda_port_apply_settings(int touch, int alphaPct, int scalePct, int haptics, int hidePad)
{
    JniCtx j; if (!j.ok()) return;
    jmethodID m = j.method("applySettings", "(IIIII)V");
    if (m) j.env->CallVoidMethod(j.act, m, (jint)touch, (jint)alphaPct, (jint)scalePct, (jint)haptics, (jint)hidePad);
}

extern "C" void zelda_port_edit_layout(int on)
{
    JniCtx j; if (!j.ok()) return;
    jmethodID m = j.method("setEditMode", "(I)V");
    if (m) j.env->CallVoidMethod(j.act, m, (jint)on);
}

extern "C" void zelda_port_reset_layout()
{
    JniCtx j; if (!j.ok()) return;
    jmethodID m = j.method("resetLayout", "()V");
    if (m) j.env->CallVoidMethod(j.act, m);
}

// Arabic text (shaping, right-to-left) rendered by Android at game resolution: ARGB pixels.
extern "C" unsigned int* zelda_port_render_text(const char* utf8, int px, int* w, int* h)
{
    JniCtx j; if (!j.ok()) return NULL;
    jmethodID m = j.method("renderText", "(Ljava/lang/String;I)[I");
    if (!m) return NULL;
    jstring js = j.env->NewStringUTF(utf8);
    jintArray arr = (jintArray)j.env->CallObjectMethod(j.act, m, js, (jint)px);
    j.env->DeleteLocalRef(js);
    if (!arr || j.env->ExceptionCheck()) return NULL;
    unsigned int* out = NULL;
    jsize n = j.env->GetArrayLength(arr);
    if (n >= 2) {
        jint hdr[2];
        j.env->GetIntArrayRegion(arr, 0, 2, hdr);
        long count = (long)hdr[0] * hdr[1];
        if (hdr[0] > 0 && hdr[1] > 0 && count + 2 <= n) {
            out = (unsigned int*)malloc((size_t)count * 4);
            j.env->GetIntArrayRegion(arr, 2, (jsize)count, (jint*)out);
            *w = hdr[0]; *h = hdr[1];
        }
    }
    j.env->DeleteLocalRef(arr);
    return out;
}

extern "C" int zelda_port_wrap_text(const char* utf8, int maxW, int px, int* offsets, int maxOut)
{
    JniCtx j; if (!j.ok()) return 0;
    jmethodID m = j.method("wrapText", "(Ljava/lang/String;II)[I");
    if (!m) return 0;
    jstring js = j.env->NewStringUTF(utf8);
    jintArray arr = (jintArray)j.env->CallObjectMethod(j.act, m, js, (jint)maxW, (jint)px);
    j.env->DeleteLocalRef(js);
    if (!arr || j.env->ExceptionCheck()) return 0;
    jsize n = j.env->GetArrayLength(arr);
    if (n > maxOut) n = maxOut;
    if (n > 0) j.env->GetIntArrayRegion(arr, 0, n, (jint*)offsets);
    j.env->DeleteLocalRef(arr);
    return (int)n;
}

// A tap from the touch layer, already converted to game coordinates (320x240). Delivered to the engine as an
// SDL user event so that it is handled on the game thread, like any other input.
extern "C" JNIEXPORT void JNICALL
Java_thesoim_zelda_onilink_ZeldaActivity_nativeTap(JNIEnv*, jclass, jint lx, jint ly)
{
    SDL_Event e;
    SDL_zero(e);
    e.type = SDL_USEREVENT;
    e.user.code = 1;
    e.user.data1 = (void*)(intptr_t)lx;
    e.user.data2 = (void*)(intptr_t)ly;
    SDL_PushEvent(&e);
}
