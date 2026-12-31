#include "input_forward.h"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <cstdio>

namespace wxr {
namespace {

// X11/XServer keycodes on the evdev layout. The names are the ones a mod
// author sees in XKeycode.java; the Windows side is the standard VK.
const KeyMapping kKeys[] = {
    {9, VK_ESCAPE, false, "KEY_ESC"},
    {10, '1', false, "KEY_1"},
    {11, '2', false, "KEY_2"},
    {12, '3', false, "KEY_3"},
    {13, '4', false, "KEY_4"},
    {14, '5', false, "KEY_5"},
    {15, '6', false, "KEY_6"},
    {16, '7', false, "KEY_7"},
    {17, '8', false, "KEY_8"},
    {18, '9', false, "KEY_9"},
    {19, '0', false, "KEY_0"},
    {20, VK_OEM_MINUS, false, "KEY_MINUS"},
    {21, VK_OEM_PLUS, false, "KEY_EQUAL"},
    {22, VK_BACK, false, "KEY_BKSP"},
    {23, VK_TAB, false, "KEY_TAB"},
    {24, 'Q', false, "KEY_Q"},
    {25, 'W', false, "KEY_W"},
    {26, 'E', false, "KEY_E"},
    {27, 'R', false, "KEY_R"},
    {28, 'T', false, "KEY_T"},
    {29, 'Y', false, "KEY_Y"},
    {30, 'U', false, "KEY_U"},
    {31, 'I', false, "KEY_I"},
    {32, 'O', false, "KEY_O"},
    {33, 'P', false, "KEY_P"},
    {34, VK_OEM_4, false, "KEY_BRACKET_LEFT"},
    {35, VK_OEM_6, false, "KEY_BRACKET_RIGHT"},
    {36, VK_RETURN, false, "KEY_ENTER"},
    {37, VK_LCONTROL, false, "KEY_CTRL_L"},
    {38, 'A', false, "KEY_A"},
    {39, 'S', false, "KEY_S"},
    {40, 'D', false, "KEY_D"},
    {41, 'F', false, "KEY_F"},
    {42, 'G', false, "KEY_G"},
    {43, 'H', false, "KEY_H"},
    {44, 'J', false, "KEY_J"},
    {45, 'K', false, "KEY_K"},
    {46, 'L', false, "KEY_L"},
    {47, VK_OEM_1, false, "KEY_SEMICOLON"},
    {48, VK_OEM_7, false, "KEY_APOSTROPHE"},
    {49, VK_OEM_3, false, "KEY_GRAVE"},
    {50, VK_LSHIFT, false, "KEY_SHIFT_L"},
    {51, VK_OEM_5, false, "KEY_BACKSLASH"},
    {52, 'Z', false, "KEY_Z"},
    {53, 'X', false, "KEY_X"},
    {54, 'C', false, "KEY_C"},
    {55, 'V', false, "KEY_V"},
    {56, 'B', false, "KEY_B"},
    {57, 'N', false, "KEY_N"},
    {58, 'M', false, "KEY_M"},
    {59, VK_OEM_COMMA, false, "KEY_COMMA"},
    {60, VK_OEM_PERIOD, false, "KEY_PERIOD"},
    {61, VK_OEM_2, false, "KEY_SLASH"},
    {62, VK_RSHIFT, false, "KEY_SHIFT_R"},
    {63, VK_MULTIPLY, false, "KEY_KP_MULTIPLY"},
    {64, VK_LMENU, false, "KEY_ALT_L"},
    {65, VK_SPACE, false, "KEY_SPACE"},
    {66, VK_CAPITAL, false, "KEY_CAPS_LOCK"},
    {67, VK_F1, false, "KEY_F1"},
    {68, VK_F2, false, "KEY_F2"},
    {69, VK_F3, false, "KEY_F3"},
    {70, VK_F4, false, "KEY_F4"},
    {71, VK_F5, false, "KEY_F5"},
    {72, VK_F6, false, "KEY_F6"},
    {73, VK_F7, false, "KEY_F7"},
    {74, VK_F8, false, "KEY_F8"},
    {75, VK_F9, false, "KEY_F9"},
    {76, VK_F10, false, "KEY_F10"},
    {77, VK_NUMLOCK, true, "KEY_NUM_LOCK"},
    {78, VK_SCROLL, false, "KEY_SCROLL_LOCK"},
    {79, VK_NUMPAD7, false, "KEY_KP_7"},
    {80, VK_NUMPAD8, false, "KEY_KP_8"},
    {81, VK_NUMPAD9, false, "KEY_KP_9"},
    {82, VK_SUBTRACT, false, "KEY_KP_SUBTRACT"},
    {83, VK_NUMPAD4, false, "KEY_KP_4"},
    {84, VK_NUMPAD5, false, "KEY_KP_5"},
    {85, VK_NUMPAD6, false, "KEY_KP_6"},
    {86, VK_ADD, false, "KEY_KP_ADD"},
    {87, VK_NUMPAD1, false, "KEY_KP_1"},
    {88, VK_NUMPAD2, false, "KEY_KP_2"},
    {89, VK_NUMPAD3, false, "KEY_KP_3"},
    {90, VK_NUMPAD0, false, "KEY_KP_0"},
    {91, VK_DECIMAL, false, "KEY_KP_DEL"},
    {95, VK_F11, false, "KEY_F11"},
    {96, VK_F12, false, "KEY_F12"},
    {104, VK_RETURN, true, "KEY_KP_ENTER"},
    {105, VK_RCONTROL, true, "KEY_CTRL_R"},
    {106, VK_DIVIDE, true, "KEY_KP_DIVIDE"},
    {107, VK_SNAPSHOT, true, "KEY_PRTSCN"},
    {108, VK_RMENU, true, "KEY_ALT_R"},
    {110, VK_HOME, true, "KEY_HOME"},
    {111, VK_UP, true, "KEY_UP"},
    {112, VK_PRIOR, true, "KEY_PRIOR"},
    {113, VK_LEFT, true, "KEY_LEFT"},
    {114, VK_RIGHT, true, "KEY_RIGHT"},
    {115, VK_END, true, "KEY_END"},
    {116, VK_DOWN, true, "KEY_DOWN"},
    {117, VK_NEXT, true, "KEY_NEXT"},
    {118, VK_INSERT, true, "KEY_INSERT"},
    {119, VK_DELETE, true, "KEY_DEL"},
};

void AppendSummary(std::string& out, const char* text) {
  if (!out.empty()) out += ", ";
  out += text;
}

bool SendInputs(const std::vector<INPUT>& inputs) {
  if (inputs.empty()) return true;
  const UINT sent = SendInput(static_cast<UINT>(inputs.size()),
                              const_cast<INPUT*>(inputs.data()),
                              static_cast<int>(sizeof(INPUT)));
  return sent == inputs.size();
}

void MakeKeyInput(INPUT& in, const KeyMapping& key, bool up) {
  ZeroMemory(&in, sizeof(in));
  in.type = INPUT_KEYBOARD;

  const UINT scancode = MapVirtualKeyW(key.vk, MAPVK_VK_TO_VSC);
  if (scancode != 0) {
    in.ki.wVk = 0;
    in.ki.wScan = static_cast<WORD>(scancode);
    in.ki.dwFlags = KEYEVENTF_SCANCODE;
    if (key.extended) in.ki.dwFlags |= KEYEVENTF_EXTENDEDKEY;
  } else {
    // A few VKs have no scancode on some layouts; fall back to the VK.
    in.ki.wVk = key.vk;
    in.ki.wScan = 0;
    in.ki.dwFlags = 0;
  }
  if (up) in.ki.dwFlags |= KEYEVENTF_KEYUP;
}

}  // namespace

const KeyMapping* LookupXKey(int xcode) {
  for (const auto& key : kKeys) {
    if (key.xcode == xcode) return &key;
  }
  return nullptr;
}

const char* XKeyName(int xcode) {
  const KeyMapping* key = LookupXKey(xcode);
  return key ? key->name : "KEY_NONE";
}

bool ForwardKeyCodes(const std::vector<int>& codes, std::string& summary) {
  std::vector<const KeyMapping*> mapped;
  char item[64];

  for (int code : codes) {
    const KeyMapping* key = LookupXKey(code);
    if (!key) {
      std::snprintf(item, sizeof(item), "%d(KEY_NONE)", code);
      AppendSummary(summary, item);
      continue;
    }
    std::snprintf(item, sizeof(item), "%d(%s)", code, key->name);
    AppendSummary(summary, item);
    mapped.push_back(key);
  }

  if (mapped.empty()) {
    AppendSummary(summary, "nothing mapped; not forwarded");
    return false;
  }

  std::vector<INPUT> downs(mapped.size());
  for (size_t i = 0; i < mapped.size(); ++i) {
    MakeKeyInput(downs[i], *mapped[i], false);
  }

  if (!SendInputs(downs)) {
    AppendSummary(summary, "SendInput(down) failed");
    return false;
  }

  // XrVersion05: setKeyPress, Thread.sleep(50), setKeyRelease.
  Sleep(50);

  std::vector<INPUT> ups(mapped.size());
  for (size_t i = 0; i < mapped.size(); ++i) {
    MakeKeyInput(ups[i], *mapped[i], true);
  }

  if (!SendInputs(ups)) {
    AppendSummary(summary, "SendInput(up) failed");
    return false;
  }

  AppendSummary(summary, "forwarded 50ms");
  return true;
}

bool ForwardMouseButtons(bool left, bool right, bool middle, bool scroll_up,
                         bool scroll_down, std::string& summary) {
  static bool prevLeft = false, prevRight = false, prevMiddle = false;
  static bool prevUp = false, prevDown = false;

  std::vector<INPUT> events;
  auto buttonEdge = [&events, &summary](bool now, bool& prev, DWORD downFlag,
                                        DWORD upFlag, const char* downName,
                                        const char* upName) {
    if (now == prev) return;
    prev = now;
    INPUT in = {};
    in.type = INPUT_MOUSE;
    in.mi.dwFlags = now ? downFlag : upFlag;
    events.push_back(in);
    AppendSummary(summary, now ? downName : upName);
  };
  auto wheelEdge = [&events, &summary](bool now, bool& prev, LONG ticks,
                                       const char* name) {
    if (now == prev) return;
    prev = now;
    if (!now) return;  // release of the scroll value sends nothing
    INPUT in = {};
    in.type = INPUT_MOUSE;
    in.mi.dwFlags = MOUSEEVENTF_WHEEL;
    in.mi.mouseData = static_cast<DWORD>(ticks);
    events.push_back(in);
    AppendSummary(summary, name);
  };

  buttonEdge(left, prevLeft, MOUSEEVENTF_LEFTDOWN, MOUSEEVENTF_LEFTUP,
             "L down", "L up");
  buttonEdge(right, prevRight, MOUSEEVENTF_RIGHTDOWN, MOUSEEVENTF_RIGHTUP,
             "R down", "R up");
  buttonEdge(middle, prevMiddle, MOUSEEVENTF_MIDDLEDOWN,
             MOUSEEVENTF_MIDDLEUP, "M down", "M up");
  wheelEdge(scroll_up, prevUp, WHEEL_DELTA, "wheel up");
  wheelEdge(scroll_down, prevDown, -WHEEL_DELTA, "wheel down");

  if (events.empty()) {
    AppendSummary(summary, "no change; not forwarded");
    return false;
  }
  if (!SendInputs(events)) {
    AppendSummary(summary, "SendInput(mouse) failed");
    return false;
  }
  return true;
}

bool ReleaseForwardedMouse(std::string& summary) {
  return ForwardMouseButtons(false, false, false, false, false, summary);
}

}  // namespace wxr
