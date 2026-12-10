// PadChat 1.25.13 (59NL) -- send chat shortcuts from the pad, the way PSO GameCube did.
//
// Blue Burst keeps 16 chat shortcuts per character (Main menu -> Shortcut; each is text, a Word
// Select phrase or a Symbol Chat). On a keyboard, F1-F12 send shortcuts 1-12 (with Function Key
// Setting on Chat Shortcuts, or Shift+F1-F12 otherwise). The pad has no way to send them: BB's Pad
// Button Config only stores 4 axes and 13 buttons, and none of those is a chat action. Shortcuts
// 13-16 cannot be sent by anything at all.
//
// This plugin adds a chord: hold the modifier (default RB) and press a D-pad direction to send
//   Up = shortcut 13, Right = 14, Down = 15, Left = 16.
// Text shortcuts go out as ordinary chat, so a shortcut holding a server command ($openbank, $save,
// ...) runs that command -- which is what makes server chat commands usable on a pad.
//
// A second chord, LB + D-pad by default, sends fixed text from widescreen.cfg instead of a shortcut
// slot (all 16 slots are spoken for: F1-F12 and the RB chord). Corellia's defaults are
//   Up = $openshop (the tool shop, anywhere in a game), Down = $opentekker; Left and Right unset.
// If both modifiers are held, the shortcut chord wins.
//
// How (all addresses 59NL):
// - The client runs its F-key handler, handle_chat_shortcuts (0x00713D40), once per frame from a
//   UI panel update, at 0x00713C36: `mov ecx, ebp; call 0x00713D40`. We retarget that call to
//   our hook, which calls the original and then checks the pad. So the chord runs on the game
//   thread, at the same point in the frame as the F-keys.
// - We repeat the F-key handler's own guards before acting: the panel's +0x1E bit 8, the panel's
//   window at +0x20 not visible (0x00730F5C), a local player (get_player_object 0x0068D5A8 with the
//   local client id at 0x00A9C4F4), and no menu open on that player (0x00689410). We also stand
//   down while the Start menu is up ([0x00A97F44] != 0, the same signal the camera plugin uses).
// - use_chat_shortcut(index) (0x0077D6D0, cdecl, index 0-15) is what F1-F12 call with 0-11. It
//   reads the slot ([0x00A95DF8] + ... + index * 0xA4) and sends it through the client's chat
//   cooldown, so a held chord cannot spam.
// - The text chord builds its own type-1 (text) shortcut entry and passes it to the body of
//   use_chat_shortcut, 0x0077D6E4 ([cdecl](entry*)), which is what 0x0077D6D0 runs once it has
//   looked the slot up: the same cooldown check, then the same text/word select/symbol dispatch.
//   So fixed text behaves exactly like a text shortcut, cooldown included.
// - Buttons come from the client's own decoded pad record (0x00AAE770, +0x34 = buttons held),
//   which works for every pad the game itself can use -- including the DualSense, which XInput
//   cannot see. Bits measured in game: D-pad Up/Down/Left/Right 0x10000/0x20000/0x40000/0x80000,
//   LB 0x10, RB 0x20, Back 0x100, L3 0x400, R3 0x800.
//
// widescreen.cfg (next to psobb.exe), read once at startup:
//   PadChat         = 1      0 turns the chord off (the hook stays in place and does nothing)
//   PadChatModifier = 0x20   pad bit(s) to hold; all of them must be held. 0x20 = RB, 0x10 = LB.
//   PadChatTextModifier = 0x10   the text chord's modifier (0 turns it off)
//   PadChatTextUp    = $openshop       text for modifier + Up (empty = nothing; up to 79 characters,
//   PadChatTextRight =                 ASCII)
//   PadChatTextDown  = $opentekker
//   PadChatTextLeft  =

#define WINVER 0x0501
#define _WIN32_WINNT 0x0501

#define _CRT_NONSTDC_NO_WARNINGS
#define _CRT_SECURE_NO_WARNINGS
#define WIN32_LEAN_AND_MEAN
#define _NO_CRT_STDIO_INLINE
#include <windows.h>
#include "util.h"

#define ADDR_HOOK_CALL        0x00713C36   // call handle_chat_shortcuts (preceded by mov ecx, ebp)
#define ADDR_HANDLE_SHORTCUTS 0x00713D40   // [thiscall](UIPanel*) -> void
#define ADDR_WINDOW_VISIBLE   0x00730F5C   // [thiscall](Window*) -> BOOL
#define ADDR_GET_PLAYER       0x0068D5A8   // [cdecl](client_id) -> TObjPlayer*
#define ADDR_MENU_OPEN        0x00689410   // [thiscall](TObjPlayer*) -> BOOL
#define ADDR_USE_SHORTCUT     0x0077D6D0   // [cdecl](index 0-15) -> void
#define ADDR_SEND_SHORTCUT    0x0077D6E4   // [cdecl](const ShortcutEntry*) -> BOOL (sent)
#define ADDR_LOCAL_CLIENT_ID  0x00A9C4F4   // dword
#define ADDR_MENU_VIEW        0x00A97F44   // dword: nonzero while the Start menu is up
#define ADDR_PAD_RECORD       0x00AAE770   // client's decoded pad, record 0

#define PAD_UP     0x00010000
#define PAD_DOWN   0x00020000
#define PAD_LEFT   0x00040000
#define PAD_RIGHT  0x00080000
#define PAD_DPAD   (PAD_UP | PAD_DOWN | PAD_LEFT | PAD_RIGHT)

// Thiscall functions with no stack arguments are called as fastcall: the object goes in ecx and
// the unused edx is harmless.
typedef BOOL  (__fastcall *window_visible_fn)(void* window, void* unused_edx);
typedef BOOL  (__fastcall *menu_open_fn)(void* player, void* unused_edx);
typedef void* (__cdecl *get_player_fn)(DWORD client_id);
typedef void  (__cdecl *use_shortcut_fn)(int index);
typedef BOOL  (__cdecl *send_shortcut_fn)(const void* entry);

// The client's chat shortcut entry: 0xA4 bytes, u32 type (1 = text) then 0x50 UTF-16 characters.
typedef struct {
  DWORD type;
  WCHAR text[0x50];
} ShortcutEntry;

static int   g_enabled = 1;
static DWORD g_modifier = 0x20;           // RB (easier to reach than LB, per play-test)
static DWORD g_prev_held = 0;
static DWORD g_text_modifier = 0x10;      // LB
static ShortcutEntry g_text[4];           // Up, Right, Down, Left; type 0 = unset

// ---------------------------------------------------------------------------
// Config: a minimal key=value reader for widescreen.cfg (this plugin links no CRT).
// ---------------------------------------------------------------------------
static int sibling_path(char* out, DWORD cch, const char* name) {
  DWORD n = GetModuleFileNameA(NULL, out, cch);
  DWORD i;

  if (n == 0 || n >= cch)
    return 0;
  while (n > 0 && out[n - 1] != '\\' && out[n - 1] != '/')
    n--;
  for (i = 0; name[i] && (n + i + 1) < cch; i++)
    out[n + i] = name[i];
  out[n + i] = 0;
  return 1;
}

// Integer after "<key> =" at the start of a line; decimal or 0x hex. `fallback` if absent.
static int cfg_int(const char* buf, DWORD got, const char* key, int fallback) {
  DWORD i;

  for (i = 0; i < got; i++) {
    DWORD k = 0;
    int value = 0, digits = 0;

    if (i && buf[i - 1] != '\n' && buf[i - 1] != '\r')
      continue;
    while (key[k] && (i + k) < got && buf[i + k] == key[k]) k++;
    if (key[k])
      continue;
    k += i;
    while (k < got && (buf[k] == ' ' || buf[k] == '\t')) k++;
    if (k >= got || buf[k] != '=')
      continue;                            // a longer key that starts with this one
    k++;
    while (k < got && (buf[k] == ' ' || buf[k] == '\t')) k++;
    if (k + 1 < got && buf[k] == '0' && (buf[k + 1] == 'x' || buf[k + 1] == 'X')) {
      for (k += 2; k < got; k++, digits++) {
        int d;
        if (buf[k] >= '0' && buf[k] <= '9') d = buf[k] - '0';
        else if (buf[k] >= 'a' && buf[k] <= 'f') d = buf[k] - 'a' + 10;
        else if (buf[k] >= 'A' && buf[k] <= 'F') d = buf[k] - 'A' + 10;
        else break;
        value = value * 16 + d;
      }
    } else {
      for (; k < got && buf[k] >= '0' && buf[k] <= '9'; k++, digits++)
        value = value * 10 + (buf[k] - '0');
    }
    return digits ? value : fallback;
  }
  return fallback;
}

// Text after "<key> =" at the start of a line, to the end of the line, trimmed, as a type-1 shortcut
// entry. Absent key: `fallback`. Present but empty: unset (type 0). Non-ASCII bytes are dropped.
static void cfg_text(const char* buf, DWORD got, const char* key, const char* fallback, ShortcutEntry* out) {
  DWORD i, n = 0;
  const char* src = fallback;
  DWORD src_len = 0;

  while (fallback[src_len]) src_len++;
  for (i = 0; i < got; i++) {
    DWORD k = 0, end;

    if (i && buf[i - 1] != '\n' && buf[i - 1] != '\r')
      continue;
    while (key[k] && (i + k) < got && buf[i + k] == key[k]) k++;
    if (key[k])
      continue;
    k += i;
    while (k < got && (buf[k] == ' ' || buf[k] == '\t')) k++;
    if (k >= got || buf[k] != '=')
      continue;                            // a longer key that starts with this one
    k++;
    while (k < got && (buf[k] == ' ' || buf[k] == '\t')) k++;
    for (end = k; end < got && buf[end] != '\r' && buf[end] != '\n'; end++) {}
    while (end > k && (buf[end - 1] == ' ' || buf[end - 1] == '\t')) end--;
    src = buf + k;
    src_len = end - k;
    break;
  }

  for (i = 0; i < src_len && n < 0x4F; i++)
    if (src[i] >= 0x20 && src[i] < 0x7F)
      out->text[n++] = (WCHAR)src[i];
  out->text[n] = 0;
  out->type = n ? 1 : 0;
}

static void load_config(void) {
  char path[MAX_PATH];
  char buf[8192];
  HANDLE h;
  DWORD got = 0;

  if (!sibling_path(path, MAX_PATH, "widescreen.cfg"))
    path[0] = 0;
  h = !path[0] ? INVALID_HANDLE_VALUE : CreateFileA(path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING,
                  FILE_ATTRIBUTE_NORMAL, NULL);
  if (h != INVALID_HANDLE_VALUE) {         // no config: got stays 0 and every default stands
    if (!ReadFile(h, buf, sizeof(buf) - 1, &got, NULL))
      got = 0;
    CloseHandle(h);
  }

  g_enabled  = cfg_int(buf, got, "PadChat", g_enabled) ? 1 : 0;
  g_modifier = (DWORD)cfg_int(buf, got, "PadChatModifier", (int)g_modifier);
  g_text_modifier = (DWORD)cfg_int(buf, got, "PadChatTextModifier", (int)g_text_modifier);
  cfg_text(buf, got, "PadChatTextUp",    "$openshop",   &g_text[0]);
  cfg_text(buf, got, "PadChatTextRight", "",            &g_text[1]);
  cfg_text(buf, got, "PadChatTextDown",  "$opentekker", &g_text[2]);
  cfg_text(buf, got, "PadChatTextLeft",  "",            &g_text[3]);
}

// ---------------------------------------------------------------------------
// Per frame, right after the client's own F-key handler.
// ---------------------------------------------------------------------------
static void __cdecl pad_chat_frame(BYTE* panel) {
  DWORD held, pressed;
  void* player;
  int index, use_slots, use_text;

  held = *(DWORD*)(ADDR_PAD_RECORD + 0x34);
  pressed = held & ~g_prev_held;           // our own edge: a press is seen exactly once
  g_prev_held = held;

  if (!g_enabled || !(pressed & PAD_DPAD))
    return;
  use_slots = g_modifier && (held & g_modifier) == g_modifier;
  use_text = !use_slots && g_text_modifier && (held & g_text_modifier) == g_text_modifier;
  if (!use_slots && !use_text)
    return;

  // The F-key handler's guards, in its order, so a chord works exactly where F1 would.
  if (*(WORD*)(panel + 0x1E) & 8)
    return;
  if (((window_visible_fn)ADDR_WINDOW_VISIBLE)(*(void**)(panel + 0x20), 0))
    return;
  player = ((get_player_fn)ADDR_GET_PLAYER)(*(DWORD*)ADDR_LOCAL_CLIENT_ID);
  if (!player || ((menu_open_fn)ADDR_MENU_OPEN)(player, 0))
    return;
  if (*(DWORD*)ADDR_MENU_VIEW)
    return;                                // Start menu: the D-pad is navigating it

  if (pressed & PAD_UP)         index = 0;
  else if (pressed & PAD_RIGHT) index = 1;
  else if (pressed & PAD_DOWN)  index = 2;
  else                          index = 3;
  if (use_slots)
    ((use_shortcut_fn)ADDR_USE_SHORTCUT)(12 + index);
  else if (g_text[index].type)
    ((send_shortcut_fn)ADDR_SEND_SHORTCUT)(&g_text[index]);
}

// Replaces `call handle_chat_shortcuts` (ecx = the UI panel). Calls the original first, so the
// F-keys behave exactly as before, then runs the pad check with every register preserved.
static void __declspec(naked) shortcutsHook(void) {
  __asm {
    push ecx
    mov  eax, ADDR_HANDLE_SHORTCUTS
    call eax                               // original F-key handler (thiscall, ecx = panel)
    pop  ecx
    pushad
    push ecx
    call pad_chat_frame
    add  esp, 4
    popad
    ret
  }
}

// No VirtualProtect: this client's .text is already RWX (see the other plugins in this repo).
static BOOL patch_shortcuts(void) {
  // Refuse to patch anything that is not byte-for-byte what was analysed.
  if (*(WORD*)(ADDR_HOOK_CALL - 2) != 0xCD8B)        // mov ecx, ebp
    return FALSE;
  if (*(BYTE*)ADDR_HOOK_CALL != 0xE8)
    return FALSE;
  if ((DWORD)(ADDR_HOOK_CALL + 5 + *(LONG*)(ADDR_HOOK_CALL + 1)) != ADDR_HANDLE_SHORTCUTS)
    return FALSE;
  *(DWORD*)(ADDR_HOOK_CALL + 1) = calc_disp32(ADDR_HOOK_CALL + 1, (ULONG_PTR)shortcutsHook);
  return TRUE;
}

__declspec(dllexport) void __stdcall load(void) {
  if (GetImageSize(0) < 0x00762000 || *(DWORD*)0x00B613FA != 0x4C4E3935) { // 59NL
    MessageBoxA(0, "PadChat: Wrong client version, expected MTethVer12513 (1.25.13)", "Error", MB_ICONERROR);
    return;
  }

  load_config();
  // Patch even when switched off: the hook checks g_enabled and otherwise only calls the original.
  if (!patch_shortcuts())
    OutputDebugStringA("PadChat: hook site did not match; pad chat shortcuts disabled\n");
}

int __stdcall DllMain(HINSTANCE hInstDLL, DWORD dwReason, LPVOID lpReserved) {
  if (dwReason == DLL_PROCESS_ATTACH)
    DisableThreadLibraryCalls(hInstDLL);

  return TRUE;
}
