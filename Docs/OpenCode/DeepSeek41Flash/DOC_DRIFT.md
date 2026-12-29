# DOC_DRIFT — manual vs source, checked 2026-12-29

Source wins. Severity: **HIGH** changes behaviour/misleads a tester, **MED**
real inaccuracy, **LOW** cosmetic/stale path.

**Active folders (owner instruction, 2026-12-29):** `Docs/general_wxr/` and
`Docs/OpenCode/DeepSeek41Flash/`. `Docs/OpenCode/TinselAlpha/` is **archival
only** (written 2026-12-05); it is not edited or treated as current. Root
`README.md` is the user manual and was updated in this session for the doc
folder roles and `-no-pointer`.

## 1. 2026-12-29 session — resolved / new drift

| Where | Claim / issue | Source truth | Status |
|---|---|---|---|
| `src/main.cpp` uncommitted diff | New `-no-pointer` flag added without usage/config text or docs; global early returns blocked panel/desktop/tray | Owner-scoped 2026-12-29: flag stays **off by default** and blocks only controller mouse/click/scroll on an XrAPI game projection (`GamePointerBlocked()` + Plane `pointerMode`). Relay menu, editor panel, desktop capture, Windows tray/notification UI and VR UI routing stay interactive. Log: `controller pointer: game-only (-no-pointer; ...)`. | **FIXED** — added to `PrintUsage`, `PrintConfig`, root README flag table, `general_wxr/VD2XRAPI05.md` |
| Root `README.md` §14 file tree | Listed `OpenCode/TinselAlpha/` as live and `OpenCode/DeepSeek41Flash/` as archival | Owner reversed this on 2026-12-29: DeepSeek41Flash is active, TinselAlpha archival | **FIXED** in root README |
| `src/main.cpp` `PrintUsage` | `-game-scale` help ended with dangling `0.019 m / 0.75 in is inside the near plane and clips).` | Belongs to `-game-distance` text already present | **FIXED** |
| `Docs/OpenCode/DeepSeek41Flash/CURRENT_STATE.md` §5 | `-panel auto` candidates listed only "VS Code, OpenCode, Code" | `kPanelCandidates` (`main.cpp:2836`): VS Code, Cursor, Devin Desktop, Windsurf, Trae, Kiro, Antigravity, Zed, OpenCode, VSCodium, Ollama, generic `Code` | **FIXED** in rewritten CURRENT_STATE |
| 2026-12-05 TinselAlpha behaviour | Previously documented only in archival folder | Folded into active set: `-no-picker` default on, `-picker` opt-in; `-no-display`/`-tracking-only`/`-headless` data-only + close-only tray popup; immersive game plane display-only (`manipulationAllowed`); `Release/` deploy rule | **FIXED** — active docs updated |
| `src/capture.cpp` WGC startup | `CreateForMonitor` blocked the main thread ~4 min when Windows `CaptureService_*` was `StopPending`, making tray right-click dead, then failed `0x80080005` | WGC item creation now runs on an MTA worker with 8 s timeout while pumping thread messages; logs stuck-service hint; `-no-pointer` scope unchanged | **FIXED** in `capture.cpp`; OS service still requires reboot/restart to clear |

### Diagnosis recorded for the right-click symptom

The other sub-agent's 5-line `-no-pointer` diff was the cause of "can't
right-click the notification bar to get the window-select popup" **when the run
included `-no-pointer`**, because it globally early-returned the desktop/panel
pointer functions:

- The relay's own tray callback/menu window works (verified 2026-12-29 with
  `-no-xr` by posting `WM_APP+1`/`WM_RBUTTONUP` to the tray HWND; menu window
  created and visible with and without `-no-pointer`).
- Owner then scoped the flag: default off; only block controller pointer/click/
  scroll relayed into an XrAPI game projection. Desktop capture, panel, menu,
  Windows notification area/tray and VR UI routing are explicitly allowed, so
  controller right-click on the tray still works with `-no-pointer` during
  desktop capture. Physical mouse, `Ctrl+Alt+M/N`, and the controller chord
  remain fallbacks.
- The active `Release/VD2XrAPI05.log` from the 12:52:59 launch shows
  non-default flags (`-forward-input`, markers off, hotkeys off,
  `-game-window "Age of Empires II Expansion"` missed → desktop), then
  `present: desktop capture failed: CreateForMonitor (HRESULT 0x80080005)` and
  `startup failed` at 12:57:01 (~4 min later). If the tray icon disappeared
  entirely, that fatal exit is the separate reason; watch for recurrence.

## 2. Still-open code/comment drift (carried, LOW)

| Item | Detail | Severity |
|---|---|---|
| Session-resource cleanup | `DestroySessionResources()` does not destroy menu/cursor/grab-dot layer swapchains; they are recreated on next use. Harmless so far. | LOW |
| Stale `MODE_VR` comment | Comment near `EndFramePresent` says "The mod decides which of the two presentations is used"; actual rule is owner-set `g_vrMode`, `MODE_VR` logged only. | LOW comment |
| Tray tooltip | Tooltip says "right-click to switch the presented window"; right-click opens the menu window. | LOW |
| Run freshness | `run.cmd` launches whatever exe is in `bin/` even if sources are newer; line-1 build stamp allows a cheap freshness check. | LOW |

## 3. Checked and consistent

- Root README and `Release/README.txt`: defaults, rig, panel list, flags,
  hotkeys, data-only tray behaviour, no-picker default, immersive grab rule,
  haptics owner-verified wording. (`Release/README.txt` was not regenerated
  into the zip this session; it already describes the 2026-12-05 Alpha build.
  It does not mention `-no-pointer` yet — add when repackaging.)
- Wire/token contract unchanged and covered by `-selftest` PASS on 2026-12-29:
  0.4 = 32 tokens, 0.5 = 41, suffix before flags, precision passes.
- `Docs/general_wxr/` haptics correction (7278 value is amplitude/level at
  runtime, relay maps to milliseconds and owner-verified) remains the shared
  truth; relay mapping stays parked.

## 4. Claims that look wrong but are correct

- `-haptics` on by default; `-forward-input` off; `-space LOCAL` default;
  `-no-pointer` off by default (when set, blocks only XrAPI game projection).
- Built-in panel and plane identical size/distance, differ only in Y.
- `-panel-distance`/`-panel-width` inert unless a `-panel-*` placement flag is
  passed; built-in rig is 1.6×0.9 m at 2.2 m.
- `MODE_VR = 0` does not stop this relay (real runtime would) — deliberate.
- FOV degrees, integer `HMD_SYNC`, suffix-before-flags, mixed precision.
- Immersive game plane display-only; coding panel still grabbable.
- Sync pixel read only, never drawn; only for game-window captures.

## 5. Historical 2026-12-02 fixes (still in force)

- Root README flag/default fixes: `-game-distance` 0.40, panel defaults
  2.0/4.8/center, built-in 1.6×0.9 rig at 2.2 m, added `-game-scale`,
  `-capture-gamma`, `-capture-scale`, `-no-panel`, `-hand-flip-z`,
  `-panel-side center`, `Ctrl+Alt+V`; stale `src/xr/client.cpp` removed.
- Panel reopen shares `FindPanelWindow()`; one `EnumWindows` pass; 5 s retry.
- `test/send_state.ps1` haptics comment corrected; `general_wxr` haptics note
  corrected (runtime value is amplitude/level, not duration in frames).
