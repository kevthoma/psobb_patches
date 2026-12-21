// PadChat -- RETIRED 2026-12-17. This plugin does nothing.
//
// It used to send chat commands from the pad (RB + D-pad). That is now the server-sent patch
// "Input shortcuts" (InputShortcuts.s in the newserv fork), which adds a keyboard chord and which
// players can switch on and off in the Patches menu.
//
// The file still ships because the patch server can replace files but not delete them: existing
// installs already have a working padchat.asi, and without this one the RB chord would keep working
// with the patch switched off. Drop it from Core/ and the patch servers once something can delete
// files from an install. The old source is in this file's history.

#define WINVER 0x0501
#define _WIN32_WINNT 0x0501
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

__declspec(dllexport) void __stdcall load(void) {
}

int __stdcall DllMain(HINSTANCE hInstDLL, DWORD dwReason, LPVOID lpReserved) {
  (void)lpReserved;
  if (dwReason == DLL_PROCESS_ATTACH)
    DisableThreadLibraryCalls(hInstDLL);

  return TRUE;
}
