#include "crash_handler.h"

#include <signal.h>
#include <unistd.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdint.h>
#include <dlfcn.h>
#include <unwind.h>
#ifdef __ANDROID__
#include <android/log.h>
#define CRASH_LOG(...) __android_log_print(ANDROID_LOG_ERROR, "ZeldaOLB", __VA_ARGS__)
#define CRUMB_LOG(...) __android_log_print(ANDROID_LOG_INFO, "ZeldaOLB", __VA_ARGS__)
#else
#define CRASH_LOG(...) ((void)0)
#define CRUMB_LOG(...) ((void)0)
#endif

static char gPath[600];
static char gCrumb[200] = "not started";
static struct sigaction gOld[NSIG];
static const int kSignals[] = {SIGSEGV, SIGABRT, SIGBUS, SIGFPE, SIGILL, SIGTRAP};

extern "C" void zelda_port_crumb(const char* step) {
    if (!step) return;
    strncpy(gCrumb, step, sizeof gCrumb - 1);
    gCrumb[sizeof gCrumb - 1] = 0;
    CRUMB_LOG("step: %s", step);
}

struct Trace { int fd; int n; };

static _Unwind_Reason_Code unwindStep(struct _Unwind_Context* ctx, void* arg) {
    Trace* t = (Trace*)arg;
    uintptr_t pc = _Unwind_GetIP(ctx);
    if (!pc || t->n >= 40) return _URC_END_OF_STACK;
    char line[512];
    int len;
    Dl_info info;
    if (dladdr((void*)pc, &info) && info.dli_fname) {
        const char* so = strrchr(info.dli_fname, '/');
        so = so ? so + 1 : info.dli_fname;
        len = snprintf(line, sizeof line, "#%02d pc %08lx  %s  (%s+%lu)\n", t->n,
                       (unsigned long)(pc - (uintptr_t)info.dli_fbase), so,
                       info.dli_sname ? info.dli_sname : "?",
                       info.dli_saddr ? (unsigned long)(pc - (uintptr_t)info.dli_saddr) : 0UL);
    } else {
        len = snprintf(line, sizeof line, "#%02d pc %p\n", t->n, (void*)pc);
    }
    if (len > 0) { ssize_t r = write(t->fd, line, (size_t)len); (void)r; }
    t->n++;
    return _URC_NO_REASON;
}

static const char* sigName(int s) {
    switch (s) {
        case SIGSEGV: return "SIGSEGV"; case SIGABRT: return "SIGABRT"; case SIGBUS: return "SIGBUS";
        case SIGFPE: return "SIGFPE";   case SIGILL: return "SIGILL";   case SIGTRAP: return "SIGTRAP";
        default: return "?";
    }
}

static void handler(int sig, siginfo_t* si, void*) {
    int fd = open(gPath, O_WRONLY | O_CREAT | O_TRUNC, 0600);
    if (fd >= 0) {
        char hdr[600];
        int len = snprintf(hdr, sizeof hdr,
                           "NATIVE CRASH\nsignal %d (%s), code %d, fault address %p\nlast step: %s\n\nbacktrace:\n",
                           sig, sigName(sig), si ? si->si_code : 0, si ? si->si_addr : NULL, gCrumb);
        if (len > 0) { ssize_t r = write(fd, hdr, (size_t)len); (void)r; }
        Trace t = {fd, 0};
        _Unwind_Backtrace(unwindStep, &t);
        close(fd);
    }
    CRASH_LOG("fatal signal %d (%s) at step '%s'", sig, sigName(sig), gCrumb);
    // Hand over to the previous handler (Android's own crash dumper) so the system still sees the crash.
    sigaction(sig, &gOld[sig], NULL);
}

extern "C" void zelda_crash_install(const char* crashFilePath) {
    strncpy(gPath, crashFilePath, sizeof gPath - 1);
    static bool done = false;
    // Alternate stack so a stack overflow can still be reported (this runs on the game thread).
    stack_t ss;
    ss.ss_sp = malloc(1 << 16);
    ss.ss_size = 1 << 16;
    ss.ss_flags = 0;
    sigaltstack(&ss, NULL);
    if (done) return;
    done = true;
    struct sigaction sa;
    memset(&sa, 0, sizeof sa);
    sa.sa_sigaction = handler;
    sa.sa_flags = SA_SIGINFO | SA_ONSTACK;
    sigemptyset(&sa.sa_mask);
    for (int s : kSignals) sigaction(s, &sa, &gOld[s]);
}
