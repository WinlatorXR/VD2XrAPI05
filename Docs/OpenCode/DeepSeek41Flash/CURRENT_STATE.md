# CURRENT_STATE — what VD2XrAPI05 is and does now

**As read from the source and verified on 2026-12-31.** `src/main.cpp` is
10,297 lines. Paths/anchors in `CODE_MAP.md` are current; the TinselAlpha folder
is archival only. Where any README disagrees, `src/` wins and `DOC_DRIFT.md`
records it.

## 1. Identity and provenance

- **Product:** `VD2XrAPI05.exe`, a Windows x64 console relay that opens an
  OpenXR session on **Virtual Desktop's VDXR** runtime and emits **XrAPI 0.4 /
  0.5** UDP to a mod running as a normal desktop window.
- **Standalone repo:** extracted from `AOEII-WXR/tools/VD2XrAPI05`; no AOE2
  paths remain. Current HEAD is `61452be` (2026-12-30, stateful mouse-button
  forwarding + main swapchain resize on capture size change), on top of
  `07c2ad8` (`-analysisMode` tooling, PNG Adler-32 fix, WGC frame-pool resize
  fix) and the 2026-12-05 `a61b229` baseline.
- **Not a runtime replacement or simulator:** no Android, container, X server,
  graphics translation, DRM path or drawn sync pixel. It replaces the source of
  the XrAPI packet while carrying the owner's real head and hands through VDXR.

## 2. Build, run and verification status

### Build [build]

```powershell
powershell -ExecutionPolicy Bypass -File .\build.ps1
```

On 2026-12-31 (release prep on top of `61452be`; full `/t:Rebuild` after the
WGC timeout use-after-free fix and doc sync):

- **0 warnings, 0 errors**, `/W4`, `/std:c++17`, `/MT`, `/O2`, `/GL`,
  `/permissive-`, `/utf-8`, build stamp `Dec 31 2026 14:06:59`.
- `-selftest`: PASS; `test/test_analysis_mode.ps1`: all checks passed.
- Output `bin\x64\Release\VD2XrAPI05.exe` + `openxr_loader.dll`.
- Copied exe and loader to `Release/`; SHA-256 matches:
  `722C01980320EFB6D0FFB8B4FA5E1D321C4A05EE2A7BC001FF0556A4C80C0199`
  (loader `B0D0EED4E2B6AEB3CE529D82DAF3DAA5DB104857D65C872884B4661142366CE2`).
- Earlier 2026-12-29 builds: `53C27283...` (PNG checksum fix), `D1A71C36...`
  (analysis tooling), `55D56EAE...` (`-no-pointer` + WGC timeout), and
  `8AC39DB3...` (analysis tooling expansion).

### Encoder self-test [build]

```powershell
.\bin\x64\Release\VD2XrAPI05.exe -selftest
```

Result 2026-12-31: **PASS**. V0.4 = 32 tokens, V0.5 = 41 tokens, order PASS,
precision PASS (pose=3, stick=1, ipd=4, fov=2, sync=0), legacy tail PASS,
input parsing PASS, frame request parsing PASS, png checksums PASS
(Adler-32("Wikipedia")=0x11E60398, CRC-32("123456789")=0xCBF43926).
`test/test_analysis_mode.ps1`
also passes under `-no-xr`: default-off creates no folder, status/manifest/
events parse, 7278 mode + InputAPI events appear, stale dead-PID folders are
cleaned.

### Run [verified]

`run.cmd` starts the exe in its own console with `-log VD2XrAPI05.log` (so it
gets a taskbar entry and closing it cannot take the caller's shell down).

### What was not verified

No headset was used in this session or in the 2026-12-02/05 doc sessions.
Presentation in VDXR, controller chords, click/drag routing, the menu in the
headset, AER/SBS split/hold, panel reopen and a 10–15 minute soak remain
**[owner]**. Haptics are owner-confirmed working and parked.

## 3. Architecture

```
Quest 3
  |  Virtual Desktop wireless stream
  v
Virtual Desktop Streamer + VDXR (OpenXR runtime on the PC)
  |
  |  xrWaitFrame / xrLocateViews / xrLocateSpace / xrSyncActions
  v
BuildFrameData -> BuildPacket -> XrVersion04/05::Encode -> UdpSender -> 127.0.0.1:7872
  ^                                                                    |
  |  7278 HMD_STATE (haptics, mode, FOV) <-------------------------------+
  |  7728 XSERVER_INPUT (K,/M,) + FORCE_VDWXR_VR <-----------------------+
  |
  +-- D3D11 + Windows Graphics Capture -> composition quads -> the headset
```

- **One loop, no socket thread.** `MainLoop()` polls events, locates poses,
  drains receive sockets, updates presentation/input, encodes/sends, ends frame.
- **Input parsing is on the main thread.** `PollSockets()` only copies raw
  datagrams into a mutex-protected queue (cap 256, at most 64/frame);
  `ConsumeInputs()` parses them.
- **Encoder mirrors the Java classes:** `XrVersion04` base packet;
  `XrVersion05` derives and appends the 9-float suffix **before** flags.
- **Send rate capped ~90 Hz** (11 ms interval); `HMD_SYNC` increments on each
  sent packet and wraps 0..255.
- **`-low-cpu`** sleeps most of `xrWaitFrame`'s busy wait with 1 ms timer
  granularity.

## 4. Feature inventory

### 4.1 Tracking and the wire

- HMD pose from the midpoint of the two `xrLocateViews` eye positions, shared
  orientation; VIEW-space locate is fallback.
- IPD = eye distance, fallback `0.063`; FOV in **degrees**, fallback 90/90.
- Hands use aim pose for 0.4 axes and grip pose for the 0.5 suffix (aim fallback
  if grip missing).
- Quaternions normalised unconditionally; degenerate → identity (never
  `0,0,0,0`).
- `HMD_ALTITUDE` = STAGE-space Y if STAGE exists, else base-space Y; offset
  sampled once a second because VDXR charges ~13 ms for that locate.
- Tracking loss holds last good pose, zeroes that hand's buttons/sticks, logs
  at most once per 2 s.
- `R` = software recenter (yaw + XZ origin, height unchanged, altitude not
  recentered).
- Hand-roll fix on by default (`-no-hand-flip-z` disables): 180° local-Z on the
  outgoing packet only; markers/panel gestures use raw orientation.

### 4.2 Buttons and sticks

- 19 booleans in runtime wire order.
- Trigger/grip pressed past 0.5 analog travel (fallback runtime boolean).
- Radial stick deadzone 0.15; directional buttons fire at ±0.7; stick press =
  runtime boolean click.
- Tracking loss clears that hand's booleans/sticks.

### 4.3 Presentation (default on)

- **D3D11** OpenXR session (`XR_KHR_D3D11_enable`) + **Windows Graphics
  Capture** (never Desktop Duplication: VD is already capturing the desktop).
- **Flat mode default.** Built-in rig: two **1.60 × 0.90 m** quads at **2.2 m**,
  desktop at `y = -0.50`, editor panel at `y = +0.50`, 0.1 m gap. A saved layout
  overrides it; `-screen-distance`/`-screen-fov` build a computed plane instead.
- **Bare launch defaults to the whole desktop** (`-no-picker` on); `-picker`
  opts back into the numbered console picker. `-game-window TITLE` /
  `-game-hwnd` select a game window; a named game attaches only after the mod
  sends its first packet; a closed game falls back to the monitor within ~2 s.
  `-no-display` / `-tracking-only` / `-headless` are explicit data-only modes.
- **VR mode is owner-chosen**, not driven by `MODE_VR`: menu checkbox, **L+R
  grip + L+R stick click** chord, or `FORCE_VDWXR_VR,1` on the input port. The
  face-locked quad is head-fixed in all axes (position/yaw/pitch/**roll**).
  Stereo face-locked quads use the runtime FOV; mono immersive prefers the
  mod's `HMD_FOVX`/`HMD_FOVY` from 7278 (runtime fallback) and sits at
  `screenDistance` (2.2 m). `MODE_VR` is logged only.
- **Immersive manipulation rule** (owner, 2026-12-05): in VR mode the game/
  desktop plane is display-only — grips cannot grab/push/scale/turn it
  (`manipulationAllowed` in `UpdateSurface`); size/distance are menu sliders.
  The coding panel remains grabbable in immersive; flat mode is unchanged;
  mono-immersive plane clicks/scroll still work.
- **`MODE_3D` selects content:** `1` = SBS, `2` = AER, else mono. Flat always
  shows the full image. Immersive SBS splits into two half-image eye quads;
  immersive AER keeps a double-wide living texture, writes only the new eye's
  half and holds the other. Sync pixel at `(5,5)`: blue = left eye, green = not
  stereo (falls back to mono immersive). Sync pixel only consulted for
  game-window captures, read not drawn.
- **Mono immersive:** face-mounted at `screenDistance` (2.2 m), keeps
  laser/mouse interactions and can show the coding panel. SBS/AER immersive
  hides the coding panel and floating helpers.
- **Force Monocular VR:** menu option + left/right eye, persisted. In immersive
  AER/SBS shows chosen eye to both and chops other half (SBS full rate, AER
  only chosen eye's frames consumed); flat mode unaffected.
- **Panel capture:** `-panel auto|on|off`, default `auto`. Priority list (one
  `EnumWindows` pass): VS Code, Cursor, Devin Desktop, Windsurf, Trae, Kiro,
  Antigravity, Zed, OpenCode, VSCodium, Ollama, generic `Code`; explicit
  `-panel-title` overrides. One panel at a time; first match stays until its
  window closes, then re-search every 5 s while none is open; 1.5×
  supersampled swapchain by default.
- **Menu panel:** relay's own settings window captured with `PrintWindow`
  (`PW_CLIENTONLY | PW_RENDERFULLCONTENT`) because WGC refuses same-process
  windows.
- **Cursor baked into captured image** at real Windows cursor position (not a
  3D billboard); exactly one surface owns/draws it.
- **Tron floor:** world-locked 10 m grid 1.5 m below eye, flat mode only.
- **Markers/lasers:** red left, blue right; grip hides that hand's laser; both
  hidden while both grips held. Grab spheres per gripping hand; grab debug
  frame quad between hands on by default, menu-toggleable. Back faces on plane,
  panel, menu.
- **Layer budget:** every visible quad including twins is a layer; VDXR drops
  frames over limit (rejected 12 with `XR_ERROR_LAYER_LIMIT_EXCEEDED`). Code
  gates optional quads.
- **Capture colour:** captures darkened `pow(gamma) * scale`, default
  1.28 / 0.84; sprites/cursor/floor exact.
- **Layouts:** flat and VR rigs stored separately and absolutely in
  `VD2XrAPI05.layout` next to exe with immersive scale, distance, grab-frame,
  monocular prefs (`prefs` 5 fields; loader accepts older 3-field files).
  Leaving VR saves VR panel and restores flat rig; entering VR restores VR panel.

### 4.4 Input routing, pointer and menu

- **Dominant hand owns cursor**; changes only on explicit action (trigger,
  A/B, X/Y, stick scroll), never on laser crossing or mid-drag.
- **Priority:** menu > panel > desktop/plane; nearer wins between panel/plane;
  hidden panel does not capture clicks.
- **Grip gates that hand's PC input**; grip + stick pushes/pulls surface; a
  grab owns the hand until release. Two-hand grab rigidly moves/scales/turns.
- **Click vs drag:** press staying within 1.5 cm is a click on release at press
  pixel; beyond that becomes a drag. Second same-hand press within 0.7 s is
  synthesized into a real double-click at first pixel. Trigger = left, A/X =
  right, B/Y = middle, stick = scroll. Flat mode only for mouse simulation.
- **Menu clicks bypass OS mouse** (`ChildWindowFromPointEx`, `BM_CLICK`,
  `LB_ITEMFROMPOINT`) so focus/foreground cannot block them.
- **`-no-pointer` (2026-12-29 owner-scoped; 2026-12-29 d975d55 narrowed to
  face-locked VR mode):** default **off**. It blocks controller
  mouse/click/scroll **only when relayed into an XrAPI game projection while
  the relay is in face-locked VR mode (`g_vrMode`)**:
  - dedicated captured game window (`g_gameMode && !g_gameIsMonitor` with
    valid `g_gameHwnd`) in face-locked VR — blocked;
  - monitor explicitly chosen as game projection (`-game-monitor` /
    `-game-window monitor`) in face-locked VR — blocked;
  - flat/2D panel mode, even with `MODE_VR != 0` from the mod — **not**
    blocked, controller mouse stays usable;
  - whole-desktop capture / monitor fallback after game close — **not**
    blocked (desktop + Windows tray stay interactive);
  - editor panel and relay menu — **never** blocked, in flat or VR modes.

  Implementation: `GamePointerBlocked()` gates `pointerMode` in `UpdateSurface`
  for the Plane surface only and requires `g_cfg.noPointer && g_gameMode &&
  g_vrMode`; grab/manipulation and 6DOF XrAPI tracking are untouched, and no
  global SendInput/cursor guards remain. Startup log prints `controller
  pointer: game-only (-no-pointer; game projection blocked, relay
  UI/desktop/tray still interactive)` only when active.
- **Tray icon / menu:** `TrayWndProc` opens the real always-on-top menu window
  on right-click, double-click or `WM_CONTEXTMENU` (verified 2026-12-29 with
  `-no-xr` by posting the tray callback; visible even with `-no-pointer`).
  Data-only mode (`-no-display`) instead gets a small `TrackPopupMenu`
  Close-or-dismiss popup because there is no presented stream to freeze.
- **Hotkeys:** `Ctrl+Alt+M`, fallback `Ctrl+Alt+N`, then `Ctrl+Shift+M`; log
  says which registered. `Ctrl+Alt+V` focuses captured panel window.
- **Menu window:** controls staged until **Apply**: VR mode, debug console, hand
  rotation fix, grab debug frame, desktop/window radio + window list (taskbar
  programs only), Force Monocular + left/right, immersive scale 0.90–1.25,
  distance 0.25–1.00 m, Reset layout, Save layout as default, Exit, Close menu.
  Caption X may be absent in the streamed desktop, so **Close menu** is the
  reliable exit. Confirmations are in-window, never modal message boxes.

### 4.5 Receive side

- **7278 `HMD_STATE`:** `L_HAPTICS R_HAPTICS MODE_VR MODE_3D HMD_FOVX HMD_FOVY`.
  `MODE_VR` logged only (relay keeps sending even on 0). `MODE_3D` selects
  content format as above. FOV logged. Relay accepts missing/invalid fields.
- **7728 `XSERVER_INPUT` (0.5 only):** `K,<codes>`, `M,<5 booleans>`,
  `FORCE_VDWXR_VR,1|0`; extra listeners `-extra-ports`. Ignored in 0.4 (socket
  closed).
- **`K` parsing:** Java `Byte.parseByte` semantics −128..127, no whitespace/junk;
  invalid/out-of-range → `KEY_NONE`, logged, skipped.
- **`M` parsing:** tolerant default (`1`, `true`, `T` = true; missing trailing
  false; unknown false marked `?`); `-strict-parse` = `Boolean.parseBoolean`
  (only literal `true`, case-insensitive).
- **Forwarding opt-in:** `-forward-input` maps keys to `SendInput` with a 50 ms
  hold; mouse `M` messages are level state (button down on false→true edge,
  up on true→false; wheel one tick per false→true edge), US layout, focused
  window. No forwarding by default. Held mouse buttons are released on clean
  shutdown (`ReleaseForwardedMouse`).
- **Haptics:** relay maps value to millisecond duration at full amplitude/150 Hz.
  Owner confirms feel works, so **parked**; runtime source treats it as
  amplitude/level. Do not change without hardware A/B (see `WIRE_AND_PORTS.md`).

### 4.6 Diagnostics

- **Build stamp** line 1 (`__DATE__ __TIME__`).
- **Once-per-second status line:** `N pps | hmd=(x,y,z) | last=... | modes ... |
  lastInput=... | state=... send=...`.
- **`-verbose`:** raw 7278/7728, raw/sent sticks, extension list, wire sample
  every 5 s, loop stage us/frame, main-thread CPU, click/route/cursor logs.
- **`-log PATH`:** share-read log tail-able while running.
- **Watchdog thread:** logs `watchdog: no frame progress for N s` when
  `xrWaitFrame` is held.
- **WGC window resize:** `PollCapture` compares `frame.ContentSize()` to the
  frame-pool size and calls `framePool.Recreate` when the game window resets
  from 800x600 menu to 1280x1024 match. Before this fix the pool stayed
  800x600, WGC clipped the 1280x1024 frame to 800x600 (top-left), and the quad
  displayed that crop stretched to the full mod FOV - a ~1.6-1.7x zoom that
  made head pitch/roll overshoot and the mod's 3D gauntlets look oversized on
  PCVR. Device used the full frame, so it was unaffected.
- **Capture diagnostics:** attach/closed/fallback/panel reopen/failure lines;
  `present: desktop capture failed: CreateForMonitor (HRESULT ...)` and
  `startup failed` are fatal at startup/poll. If Windows' per-user
  `CaptureService_<id>` is stuck `StopPending`, DCOM blocks WGC item creation
  for ~4 min and returns `0x80080005`; while blocked the old build's main
  thread could not pump the tray icon (right-click dead even with physical
  mouse, while Steam's tray icon worked). `capture.cpp` now creates WGC items
  on an MTA worker with an 8 s timeout while pumping thread messages, so the
  tray/menu stays responsive and the log reports the timeout/service hint;
  reboot Windows or force-restart `CaptureService_*` to clear the system state.
- **`-dump-frame PATH`:** writes first composited cursor-bearing main-layer
  frame as 32-bit BMP.
- **`-analysisMode [1|0]` (default off):** creates
  `%TEMP%\VD2XrAPI05_<pid>\` with `request.txt` (queued frame requests:
  `frames`/`count`, `interval_ms`, `delay_ms`, `duration_ms`+`fps`,
  `name`, `source=main|panel|menu`, `timeout_ms`), atomic PNGs
  `<name>_r<id>_<nnn>.png`, atomic `manifest.json`, once-a-second
  `status.json` (relay, HMD look, modes, capture, frame queue, hands),
  `events.jsonl` (requests, buttons, InputAPI, mode/VR changes, capture/panel
  events, stalls), and stall evidence `stall_NN.png` + `.json` after 3 s WGC
  stall. Requests time out rather than wedging the queue; stale dead-PID
  folders are cleaned on start. Full details in root `README.md` 5.4 and
  `Docs/general_wxr/VD2XRAPI05.md`. Frame-capture live path is **[owner]/
  [unverified]** until a presented VR session tests it. PNG Adler-32 was fixed
  from a broken byte-counter stub to RFC 1950 and self-tested.

## 5. Verified defaults (source truth)

From `Config` (`src/main.cpp:144-204`) and built-in rig (`:932-939`). Placement
flags `-screen-*`/`-panel-*` only override the built-in rig when passed.

| Setting | Default | Notes |
|---|---|---|
| `-xrapi` | `0.5` | 0.4 does not open 7728 and ignores `-extra-ports` |
| `-ip` | `127.0.0.1` | bind/send address |
| `-port-out` | `7872` | tracking |
| `-port-in` | `7278` | HMD_STATE |
| `-port-input` | `7728` | XSERVER_INPUT, 0.5 only |
| `-extra-ports` | none | 0.5 only |
| `-forward-input` | off | maps K/M to `SendInput`; debug use |
| `-strict-parse` | off | tolerant M parsing |
| `-space` | `LOCAL` | falls back to LOCAL if STAGE unavailable |
| `-immersive` / `-sbs` | off | send flags `F,F` |
| `-flipX/Y/Z` | off | diagnostic mirror only |
| `-haptics` | **on** | `-no-haptics` disables |
| `-present` | **on** | D3D11 + WGC presentation |
| `-no-display` / `-tracking-only` / `-headless` | off | explicit data-only modes; never automatic |
| `-game-window` | empty (desktop) | title substring; `desktop`/`monitor`/`none` special |
| `-game-hwnd` | empty | explicit HWND |
| `-no-picker` | **on** | bare launch = whole desktop, no prompt |
| `-picker` | off | opt back into console window picker |
| `-game-monitor` | off | full primary monitor as game layer |
| `-monitor` | `0` | primary |
| `-game-distance` | **0.40 m** | menu slider 0.25–1.00 m; below 0.019 m renders black |
| `-game-scale` | **1.0** | menu slider 0.90–1.25; flag range 0.5–2.0 |
| `-screen-distance` | 2.2 m | only when `-screen-*` used |
| `-screen-fov` | 58° | only when `-screen-*` used |
| `-capture-gamma` | 1.28 | captures only |
| `-capture-scale` | 0.84 | captures only |
| `-panel` | `auto` | priority list: VS Code, Cursor, Devin Desktop, Windsurf, Trae, Kiro, Antigravity, Zed, OpenCode, VSCodium, Ollama, Code |
| `-panel-title` | empty | substring match; overrides list |
| `-panel-distance` | 2.0 m | only when `-panel-*` used |
| `-panel-width` | 4.8 m | only when `-panel-*` used |
| `-panel-side` | `center` | only when `-panel-*` used |
| `-panel-ss` | 1.5 | 1.0–2.0 |
| `-panel-gap` | 0.15 m | only when `-panel-*` used |
| `-force-monocular` eye | right (`1`) | 0=left, 1=right; persisted |
| `-markers` | on | `-no-markers` hides all sprites |
| `-outlines` | off | `-no-outlines` explicit off |
| `-hand-flip-z` | **on** | `-no-hand-flip-z` disables |
| `-no-pointer` | off | block controller PC pointer/click/wheel only on XrAPI game projection in face-locked VR mode; flat/2D panel keeps pointer usable; relay menu/panel/desktop/tray stay interactive; logs game-only |
| `-analysisMode` | off | opt-in agent tooling (`%TEMP%\VD2XrAPI05_<pid>` frame requests/manifest/status/events/stall evidence) |
| `-low-cpu` | off | sleeps `xrWaitFrame` spin |
| `-flags-before-suffix` | off | runtime order is suffix then flags |
| `-no-xr` | off | receive-only diagnostic; still opens 7278/7728 |
| `-no-hotkeys` | off | Ctrl+C still quits |
| `-verbose` | off | diagnostics |

**Built-in rig:** panel `{0, +0.50, -2.20}`, plane `{0, -0.50, -2.20}`, both
`1.60 × 0.90 m`, facing straight ahead. `VD2XrAPI05.layout` overrides poses and
saved prefs; explicit `-game-scale`/`-game-distance` win over the file.

## 6. Hard limits

- XrApi **0.4/0.5 only**; no 0.6/0.7, binary packets, locate spaces,
  reference-space/controller declarations or locate requests.
- Sync pixel read, not drawn. AER/SBS are flat per-eye quads; no per-eye
  projection, reprojection, lens correction or red-channel frame sync.
- No Android/container/X server/graphics translation/DRM.
- No comfort/latency/device frame-time answers; those stay on headset.
- VDXR only (name must contain `VirtualDesktopXR` or `VDXR`; `-no-xr` excepted).

## 7. Owner verification checklist

1. Build stamp line 1 matches newest source.
2. `OpenXR runtime: "VirtualDesktopXR"`, `VDXR detected: yes`, expected ports,
   `state=FOCUSED`, ~90 pps, `hmd=` moving.
3. Flat rig two panels; VR chord face-locks/toggles back; no double roll.
4. Markers red left/blue right; trigger/A/B/X/Y/stick clicks reach desktop,
   panel, menu; grip gating; click vs drag feel.
5. Panel auto-pick and close/reopen on PC (desktop action; minimize is not a
   reliable WGC test); OpenCode-only case if cheap.
6. Close captured game window → monitor fallback ~2 s and flat mode.
7. SixDOFinator A-cycle: mono, SBS, AER, Force Monocular L/R, green-pixel mono
   fallback; watch AER readback stutter on weak PC.
8. Menu: Apply gating, Reset/Save enablement, monocular persistence, Close
   menu, Exit confirm.
9. **Pointer/tray check with `-no-pointer`:** log says
   `controller pointer: game-only (-no-pointer; ...)`; in desktop capture,
   controller right-click on the captured Windows notification-area relay tray
   icon still opens the menu window/window picker; in face-locked VR mode with
   a game-window capture, controller pointer/click/scroll into the game plane
   is ignored while the editor panel, relay menu and desktop/tray (after game
   fallback) still work. In flat/2D panel mode the controller pointer remains
   usable even over a game window. Default launch (no flag) behaves as before
   and logs no game-only line.
10. Haptics: owner-confirmed; recheck only if mapping changed.
11. 10–15 min soak with menu open/close and two VR toggles; watch memory, pps,
    watchdog, and capture-failure log lines.
12. **`-analysisMode 1` live check (PCVR):** drop a `request.txt` with
    `frames=1` and confirm PNG + manifest frame metadata; test `source=panel`
    with a panel open and timeout when closed; check `status.json` moves with
    HMD/hands and `events.jsonl` records a button press. Off by default leaves
    no temp folder.
13. **WGC resize / pitch-roll check (PCVR):** confirm `status.json` capture
    main becomes 1280x1024 in a match (not stuck 800x600), frame PNG is
    1280x1024, head pitch/roll now matches device feel, and gauntlets are
    normal size at the original model scale. Also verify the new mod UI trigger
    left-click over top/bottom HUD with units selected (build `6436958B...`).

## 8. Why it can lower the PC hardware floor

A Quest-targeted XrAPI mod run natively on PC skips Box64/Wine and the
SteamVR/OpenVR stack; the relay is ~90 Hz tracking plus optional WGC capture and
flat quad composition. The mod's render budget was sized for standalone
hardware, so the PC gets more power/cooling headroom. Caveat: presentation is
flat per-eye quads, not a quality stereo compositor. Measure game frame time
with PresentMon/GPU overlay and relay CPU with `-verbose`; do not infer one from
the other.
