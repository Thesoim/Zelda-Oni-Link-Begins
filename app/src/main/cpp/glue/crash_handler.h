#pragma once
// Minimal in-app crash reporter (native). On a fatal signal it writes <dir>/crash.log with the signal,
// the last startup step ("crumb") and a symbolised backtrace; the Java side shows it on the next launch.
extern "C" {
void zelda_crash_install(const char* crashFilePath);
void zelda_port_crumb(const char* step);      // remembers "what the game was doing" (also goes to logcat)
}
