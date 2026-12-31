// InputAPI -> Windows SendInput translation.
//
// This is used ONLY by the optional -forward-input path: the relay receives
// XServer keycodes / mouse buttons from a mod on 7728 and, when explicitly
// asked, sends them to Windows. Tracking never goes through this file.
//
// The X keycode numbering follows the XServer/X11 table used by
// XeRxKEYs' XKeycode.cs. Only codes that fit Java's Byte.parseByte range
// (-128..127) can arrive, so the table covers 9..127.

#pragma once

#include <string>
#include <vector>

namespace wxr {

struct KeyMapping {
  int xcode;
  unsigned short vk;
  bool extended;
  const char* name;
};

const KeyMapping* LookupXKey(int xcode);

// "KEY_NONE" when there is no mapping, otherwise the table's name.
const char* XKeyName(int xcode);

// Press every mapped key together, hold 50 ms, release together. Unknown codes
// are skipped and named in the summary. Returns false when nothing was sent.
bool ForwardKeyCodes(const std::vector<int>& codes, std::string& summary);

// Forward an InputAPI M level state to Windows as mouse button edges: each
// button goes down when its value becomes true and stays down until a later M
// reports false. Wheel Up/Down emit one WHEEL tick on a false->true edge.
// Returns false when nothing changed (or SendInput failed). This is a level
// passthrough so click-and-drag works: the old 50 ms pulse released the Windows
// button while the mod's trigger was still held.
bool ForwardMouseButtons(bool left, bool right, bool middle, bool scroll_up,
                         bool scroll_down, std::string& summary);

// Release any mouse buttons this module is currently holding down (shutdown /
// session cleanup), regardless of the last M message.
bool ReleaseForwardedMouse(std::string& summary);

}  // namespace wxr
