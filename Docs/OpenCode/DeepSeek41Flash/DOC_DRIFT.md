# DOC_DRIFT — manual vs source, 2026-12-02

Read this before trusting any prose about defaults. The source is the truth;
this page records where the product docs have not caught up, with enough detail
to fix them without re-reading the code.

Severity:

- **HIGH** — changes behaviour or misleads a tester about what the tool does.
- **MED** — a real inaccuracy, but unlikely to break a test.
- **LOW** — stale path, stale example, or cosmetic.

**Status 2026-12-02:** the root `README.md` and `Release/README.txt` were
brought in line with the source, the panel reopen asymmetry was fixed in code,
and the `general_wxr` haptics note was corrected. Rows marked **FIXED** below are
history, not open drift. Haptics are **PARKED**: the owner confirms the relay's
current mapping works, so the relay code is unchanged.

## 1. Root `README.md`

Line numbers below are the **pre-fix** README.

| Line(s) | Was | Source truth | Status |
|---:|---|---|---|
| 76 | `cd tools\VD2XrAPI05` | This repository **is** the tool; build from the repo root. | **FIXED** |
| 209, 765 | `-game-distance` default `0.30` | `gameDistance = 0.40f` (`main.cpp:176`); menu slider 0.25–1.00, default 0.40 | **FIXED** |
| 214 | `-panel-distance` default `1.0` | `2.0f` (`main.cpp:182`) | **FIXED** |
| 216 | `-panel-width` default `1.6` | `4.8f` (`main.cpp:183`) | **FIXED** |
| 218 | `-panel-side right/left`, default `right` | accepts `right`, `left` or `center`; default `panelCentered = true` (`main.cpp:187-188`) | **FIXED** |
| 236 | "flat plane … a 58° wide screen 2.2 m away" | Built-in rig is two **1.60 × 0.90 m** quads at 2.2 m (`main.cpp:905-912`); `58°`/`-screen-fov` applies only when `-screen-distance` or `-screen-fov` is passed (`main.cpp:2703-2715`) | **FIXED** |
| 240 | "The VS Code panel opens closer (1.0 m)" | Built-in panel is at the same 2.2 m, `y=+0.50` above the plane's `y=-0.50` (`main.cpp:905-912`) | **FIXED** |
| 212 | `-panel auto` "looks for a `Visual Studio Code` window" | Startup and the 5 s reopen scan share `FindPanelWindow()`: VS Code, Cursor, Devin Desktop/Windsurf, Trae, Kiro, Antigravity, Zed, OpenCode, VSCodium, Ollama, then `Code`; explicit `-panel-title` overrides. Only one panel is attached at a time. | **FIXED** |
| 140–165 | flag table | Added `-game-scale`, `-capture-gamma`, `-capture-scale`, `-no-panel`, `-hand-flip-z`, `-panel-side center`, and the `Ctrl+Alt+V` panel-focus hotkey. | **FIXED** |
| 370 | "this project's own `src/xr/client.cpp`" | No such file exists in the standalone tree; the reference was inherited from the AoE2 mod. | **FIXED** |
| 524, 535, 804 | haptics described as runtime-parity milliseconds | The relay maps the value to a millisecond duration at amplitude 1; the runtime source uses amplitude with a fixed pulse. The owner confirms the relay feel works, so the relay mapping is unchanged and the README now calls it owner-verified, not runtime-identical. | **PARKED** |

Other root-README claims checked and still correct: 0.4/0.5 scope, `client0`,
suffix-before-flags, mixed precision, integer `HMD_SYNC`, tracking-loss hold,
haptics-on-by-default, forwarding-off-by-default, menu/panel priority, layer
budget, near-plane black, WGC instead of duplication, PrintWindow for the menu,
Apply gating, and the `Ctrl+Alt+M`/`N`/`Shift+M` fallback order.

## 2. `Release/README.txt`

| Line | Was | Source truth | Status |
|---:|---|---|---|
| 74 | "Ctrl+Alt+N (or Ctrl+Alt+M if free)" | The code tries **M, then N, then Ctrl+Shift+M**, and logs which registered (`main.cpp:8171-8183`) | **FIXED** — list corrected, `Ctrl+Alt+V` added |
| 91 | haptics "use the mod's own values (milliseconds, 150 Hz)" | The relay maps values to milliseconds at 150 Hz; owner-verified | **FIXED** — wording says owner-verified |
| 99 | immersive distance default 0.40 | Correct | — |

The rest of `Release/README.txt` (setup, picker, controls, scope, credits) is
consistent with the code.

## 3. Test scripts

| File / line | Was | Source truth | Status |
|---|---|---|---|
| `test/send_state.ps1:11` | "Haptics are a duration in frames" | The relay maps the value to milliseconds; the runtime source describes a level. | **FIXED** — comment now says milliseconds and points at `general_wxr` |
| `test/send_state.ps1:12-13` | "MODE_VR 0 stops the runtime's inbound stream; the relay just logs it" | Correct for the runtime and the relay | — |
| `test/sniff_xrapi.ps1:7-11` | 0.4 = 32, 0.5 = 41; token positions | Correct; matches `-selftest` | — |
| `test/send_inputapi.ps1:18-22` | tolerant `M,1` is left true; strict is false; bad K is `KEY_NONE` | Correct | — |

## 4. `Docs/general_wxr/` — corrected in this session

These are shared files; the corrections are general to every XrAPI client, not
just this relay.

| File / line | Old claim | Corrected to |
|---|---|---|
| `XRAPI_V0_4_DESC.md` §4, haptics bullet | "vibration duration in frames … not an amplitude" | The 7278 value is an **amplitude/level**. The runtime passes it to `vibrateController` as intensity with a fixed internal duration and decays it by 0.1 per frame. `main` uses a 1 ms pulse; `cmod_bionic` uses 1 s. See `WIRE_AND_PORTS.md` §5 for citations. |
| `README.md` "Haptics never stop" | "Haptics are a duration in frames, so decay the number you send" | The value is a level; sending 0 does not clear it because only values > 0 are stored, and the runtime decays it by 0.1 per frame. |
| `VD2XRAPI05.md` §3 presentation paragraph | "a 58 degree screen 2.2 m away" | Current built-in rig is two 1.6 × 0.9 m panels at 2.2 m; `-screen-distance`/`-screen-fov` build a computed plane instead. |

Deliberately **not** changed:

- `TOOLS.md:150` and `VD2XRAPI05.md:13` say `tools/VD2XrAPI05`. That is correct
  in a game repository where the tool is vendored under `tools/`; this standalone
  repo is the exception. Our docs give the standalone paths.
- `VD2XRAPI05.md` §5 pitfalls are still valid: WGC vs duplication, near-plane
  black, layer order/limit, launcher title collision, hand roll, tracking loss,
  focus/`SYNCHRONIZED`, DPI, null `HWND`, grab-state expiry, panel angular size.

## 5. Code/document inconsistencies that are not just prose

| Item | Detail | Severity |
|---|---|---|
| Panel reopen candidate list | Startup and `TryReopenPanel()` now share `FindPanelWindow()`, which uses `Visual Studio Code`, `OpenCode`, `Code` (or the explicit `-panel-title`). OpenCode now reopens like VS Code. | **FIXED** |
| Session-resource cleanup | `DestroySessionResources()` destroys main, panel, marker, laser and grab-frame swapchains, but not the **menu**, **cursor** or **grab-dot** layers. Those are destroyed at the next `CreateLayerSwapchain`, which can run after the session is gone. Harmless so far (also noted in the AoE2 handover). | **LOW** |
| Stale comment on `MODE_VR` | A comment near `EndFramePresent` still says "the mod decides which of the two presentations is used"; the actual rule is `ModFaceLocked() == g_vrMode`, owner-chosen. `g_lastModeVr` is logged only. | **LOW** comment |
| Tray tooltip | The icon tooltip says "right-click to switch the presented window"; right-click actually opens the full menu, like double-click. | **LOW** |
| `-game-window monitor` | Both `-game-window monitor` and `-game-monitor` are accepted; the usage text lists only the latter. | **LOW** |
| `-hand-flip-z` / `-no-panel` | Both were accepted and in `PrintUsage` but absent from the README flag table. | **FIXED** — both now documented |

## 6. Claims that look suspicious but are correct

- **`-haptics` is on by default** even though the relay is a development tool;
  `-no-haptics` exists for quiet testing. `main.cpp:159`.
- **`-space LOCAL` is the default**, with a fallback to LOCAL if STAGE is
  unavailable; `-space STAGE` is opt-in. `main.cpp:1264-1271`.
- **The built-in plane and panel are the same size and distance**, one above the
  other. That is intentional, not a copy/paste bug: `kDefaultPanelPose` /
  `kDefaultPlanePose` differ only in Y.
- **`-panel-distance`/`-panel-width` do not affect the built-in rig** unless a
  `-panel-*` placement flag is passed; the built-in rig is the captured default
  the owner liked (`UpdatePresentationLayout`, `main.cpp:2699-2745`).
- **The renderer is not used for the game image.** Even though a D3D11 session
  exists, the game is a captured window on a quad; the relay never draws the
  game's frames and never draws a sync pixel.
- **`-forward-input` is off** even though the InputAPI path is implemented. That
  is deliberate; a stray `K,`/`M,` must not type into the PC.
- **`-no-xr` still opens 7278/7728** and keeps the status line alive; it is the
  right mode for testing InputAPI without a headset.
- **`-low-cpu` is not a fix for presentation cost**, only for the relay's share
  of `xrWaitFrame`; VDXR's compositor still costs what it costs.

## 7. Status of the fixes

- **Haptics** — parked. The owner confirms the relay mapping works; no code
  change, and the README now says owner-verified rather than runtime-identical.
- **Root README** — updated: defaults, rig, flags, hotkeys, haptics wording,
  build path, file tree, stale `src/xr/client.cpp` reference.
- **`Release/README.txt`** — updated: hotkey fallback list, `Ctrl+Alt+V`,
  haptics wording.
- **Panel reopen** — fixed in code with `FindPanelWindow()`; startup and reopen
  share the same list.
- **`test/send_state.ps1`** — haptics comment corrected.

Remaining items are the low-priority comment/tooltip/cleanup notes in
`NEXT_WORK.md` §5 and the owner-only headset verification in §4. Only then
consider new features; the wire and presentation are already beyond what the
manual described.
