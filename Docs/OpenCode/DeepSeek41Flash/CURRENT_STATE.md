# CURRENT_STATE — what VD2XrAPI05 is and does now

**As read from the source on 2026-12-02.** This page replaces prose guesses with
what `src/` actually does. Line references are to the standalone tree; they will
move as the file is edited.

## 1. Identity and provenance

- **Product:** `VD2XrAPI05.exe`, a Windows x64 console relay that opens an
  OpenXR session on **Virtual Desktop's VDXR** runtime and emits **XrAPI 0.4 /
  0.5** UDP to a mod running as a normal desktop window.
- **Standalone now:** this repository is the tool on its own. It was extracted
  from `AOEII-WXR/tools/VD2XrAPI05`; the initial commit here (`1e23853`) carries
  only `.gitignore`, `LICENSE` and a two-line `README.md`, while the tool itself
  arrived in the working tree. The solution and project files are self-contained
  and carry no AOE2 path.
- **Not a runtime replacement.** There is no Android, no container, no X
  server, no graphics translation, no DRM path and no sync pixel. It replaces
  exactly one thing: the source of the XrAPI packet. Everything downstream is
  the mod, unmodified.
- **Not a simulator.** Unlike `XrAPIUDPTester`, it carries the owner's real head
  and hands through a real OpenXR implementation.

## 2. Build, run and verification status

### Build [build]

```powershell
powershell -ExecutionPolicy Bypass -File .\build.ps1
```

`build.ps1` finds VS with `vswhere`, runs `fetch_openxr.ps1` (pinned OpenXR
Loader **1.1.65**), then builds `Release|x64`. On 2026-12-02, including a
rebuild after the panel-reopen fix:

- **0 warnings, 0 errors**, `/W4`, `/std:c++17`, `/MT`, `/O2`, `/GL`.
- Output: `bin\x64\Release\VD2XrAPI05.exe` + `openxr_loader.dll`.
- Linked: `openxr_loader.lib`, `ws2_32.lib`, `d3d11.lib`, `dxgi.lib`,
  `d3dcompiler.lib`, `windowsapp.lib`.

### Encoder self-test [build]

```powershell
.\bin\x64\Release\VD2XrAPI05.exe -selftest
```

Result on 2026-12-02: **PASS**.

```
V0.4 (32 tokens): client0 ... FF
V0.5 (41 tokens): client0 ... <9 suffix values> FF
float format: -0.0 -> 0.000, nan -> 0.000, one-decimal -0.0 -> 0.0
wire order: 0.4 sync=0 flags=FF; 0.5 buttons=... suffix=... flags=FF
legacy tail: flags=FF suffix=... (PASS)
precision: pose=3 stick=1 ipd=4 fov=2 sync=0 (order PASS/precision PASS)
input parsing: PASS
selftest: PASS
```

### Run [verified]

`run.cmd` starts the exe in its own console with
`-log VD2XrAPI05.log`, which is the right way to launch it: the relay then has a
taskbar entry and closing it cannot take the caller's shell with it.

### What was not verified

No headset was used in this session. The following remain **[owner]**:
the presentation in VDXR, the controller chords, click/drag routing, the menu
window in the headset, and a 10–15 minute soak. Haptics are owner-confirmed
working and are not on the open list.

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
  |  7278 HMD_STATE (haptics, mode, FOV) <-------------------------------
  |  7728 XSERVER_INPUT (K,/M,) + FORCE_VDWXR_VR <-----------------------
  |
  +-- D3D11 + Windows Graphics Capture -> composition quads -> the headset
```

- **One loop, no socket thread.** `MainLoop()` polls events, locates poses,
  drains receive sockets, updates presentation and input, encodes and sends,
  then ends the frame.
- **Input parsing is on the main thread.** `PollSockets()` only copies raw
  datagrams into a mutex-protected queue; `ConsumeInputs()` parses them, the
  same separation `XrVersion05.consumeInputs` uses. Queue cap 256, at most 64
  datagrams per frame.
- **The encoder mirrors the Java classes.** `XrVersion04` builds the base packet;
  `XrVersion05` derives from it and appends the 9-float suffix before the flag
  token, because the runtime does `encode(...) + getFlags()`.
- **The send rate is capped at ~90 Hz** (11 ms interval). `HMD_SYNC` increments
  only on a successfully sent packet and wraps 0..255.
- **`-low-cpu` sleeps most of `xrWaitFrame`'s busy wait**, using 1 ms timer
  granularity; without it a live VDXR session can cost a core inside the
  runtime.

## 4. Feature inventory

### 4.1 Tracking and the wire

- HMD pose from the midpoint of the two `xrLocateViews` eye positions, with the
  shared eye orientation; VIEW-space locate is only a fallback.
- IPD is the distance between the two eye positions, fallback `0.063`; FOV is
  `angleRight-angleLeft` / `angleDown-angleUp` in **degrees**, fallback `90/90`.
- Hands use the aim pose for the 0.4 axes and the grip pose for the 0.5 suffix.
  A missing grip falls back to the aim quaternion.
- **Quaternions are normalised before sending**, unconditionally. Degenerate
  quaternions become identity.
- **`HMD_ALTITUDE`** is STAGE-space Y when a STAGE space exists, otherwise
  base-space Y. The VIEW→STAGE offset is sampled once a second because VDXR
  charges ~13 ms for that locate; the base-space height is offset instead.
- **Tracking loss holds the last good pose** and zeroes that hand's buttons and
  sticks; the loss is logged at most once per two seconds.
- **Recenter (`R`) is software**: current HMD yaw and XZ become the origin for
  subsequent packets; height is unchanged.
- **Hand roll fix is on by default** (`-no-hand-flip-z` disables it): a 180°
  local-Z roll is applied to the **outgoing packet only**, so markers and panel
  gestures still use the raw OpenXR orientation.

### 4.2 Buttons and sticks

- 19 booleans in the runtime's wire order.
- Trigger and grip count as pressed past **0.5 of analog travel**, falling back
  to the runtime boolean if no analog value exists.
- Stick deadzone is **radial, 0.15**; directional buttons fire at **±0.7**.
- Stick press is the runtime's boolean click.
- Tracking loss clears all of that hand's booleans and sticks.

### 4.3 Presentation (default on)

- Opens a **D3D11** OpenXR session (`XR_KHR_D3D11_enable`) and captures with
  **Windows Graphics Capture**, not Desktop Duplication: Virtual Desktop is
  already capturing the desktop, and a second duplication on the same output
  fails.
- **Flat mode is the default.** The built-in rig is two **1.60 × 0.90 m** quads
  at **2.2 m**: desktop at `y = -0.50`, VS Code/panel at `y = +0.50`, 0.1 m gap.
  A saved layout overrides it.
- **VR mode is owner-chosen**, not driven by `MODE_VR`: menu checkbox, the
  **L+R grip + L+R stick click** chord, or `FORCE_VDWXR_VR,1` on the input port.
  The face-locked quad follows position, yaw and pitch with world up; it does
  **not** inherit head roll. `MODE_VR` is logged but does not change the mode.
- **`MODE_3D` selects content, not presentation:** `1` = SBS, `2` = AER,
  everything else = mono. Flat mode always shows one full panel (the pre-split
  SBS image or the AER living SBS image) with no 3D. Immersive SBS splits the
  capture into two half-image eye quads; immersive AER keeps a double-wide
  living texture, writes only the new frame's eye half, and holds the other.
  The sync pixel at `(5,5)` selects the AER eye (blue = left, otherwise right);
  green there means "not stereo" and falls back to mono immersive.
- **Mono immersive** is face-mounted but pushed to the flat-screen distance
  (`screenDistance`, 2.2 m default), keeps the laser/mouse interactions, and
  can show the coding panel. SBS/AER immersive hides the coding panel and all
  floating helpers.
- **Force Monocular VR** is a menu option plus left/right choice, persisted in
  the layout. In immersive AER/SBS it shows the chosen eye to both eyes and
  chops the other half; SBS keeps full rate, AER consumes only the chosen eye
  (lower rate). Flat mode still shows the full SBS/living image.
- **Game capture:** `-game-window TITLE` / `-game-hwnd`; a named window is only
  attached after the mod sends its first packet, so a launcher with the same
  title is ignored. A closed game window falls back to the full monitor within
  about two seconds.
- **Panel capture:** `-panel auto|on|off`, default `auto`. At startup and on
  reopen, `auto` uses the same priority list: VS Code, Cursor, Devin Desktop,
  Windsurf, Trae, Kiro, Antigravity, Zed, OpenCode, VSCodium, Ollama, then a
  generic `Code` fallback. Only one panel is shown; the first match stays until
  its window closes, then the relay re-searches every 5 s while none is open.
  The lookup is one `EnumWindows` pass, not one pass per candidate, and it runs
  only on the 5 s retry when no panel is attached. An explicit `-panel-title`
  overrides the list. The panel is a WGC capture with a 1.5× supersampled
  swapchain by default.
- **Menu panel:** the relay's own settings window is captured with
  `PrintWindow` (`PW_CLIENTONLY | PW_RENDERFULLCONTENT`) because WGC refuses a
  window owned by the calling process.
- **The cursor is baked into the captured image** at the real Windows mouse
  position, not drawn as a 3D billboard. One cursor per frame, on the surface
  that owns the pointer.
- **Tron floor:** a world-locked 10 m grid, 1.5 m below the eye, flat mode only.
  It replaced a head-locked skybox that made the owner seasick.
- **Markers/lasers:** red left, blue right; grip hides that hand's laser; both
  hidden while both grips are held.
- **Grab spheres:** one per gripping hand; **grab debug frame:** one translucent
  quad (cyan border, faint fill) drawn between the hands during a two-hand grab,
  on by default and toggleable in the menu.
- **Back faces:** the plane, panel and menu each get a reversed twin with the
  same image so they stay readable from behind.
- **Layer budget:** every visible quad, including twins, is a layer. VDXR
  rejected a 12-layer submission with `XR_ERROR_LAYER_LIMIT_EXCEEDED`, so the
  code gates optional quads (`quads.size() < 14` for twins, `<= 9` for the grab
  frame).
- **Capture colour:** captures are darkened in the capture shader with
  `pow(gamma) * scale`, default **1.28 / 0.84**. Sprites, cursor and floor use a
  different shader and stay exact.
- **Layouts:** flat and VR rigs are stored separately and absolutely in
  `VD2XrAPI05.layout` next to the exe, together with the immersive scale,
  distance and grab-frame preference. Leaving VR saves the VR panel and restores
  the flat rig; entering VR restores the VR panel. `Reset layout` and `Save
  layout as default` are enabled only when they would change something.

### 4.4 Input routing and the menu

- **Dominant hand owns the cursor.** It changes only on an explicit action
  (trigger, A/B, X/Y, stick scroll), never on a laser crossing an edge, and
  never while a mouse button is held.
- **Priority among visible surfaces:** menu first, panel second, desktop/plane
  third; between panel and plane the nearer surface wins. A hidden panel does
  not capture a click.
- **Grip gates that hand's PC input**; grip + stick still pushes/pulls the
  surface. A hand holding a grab owns it until release.
- **Click vs drag:** a press that stays within **1.5 cm** of hand travel is a
  click dispatched on release at the press pixel; beyond that it becomes a drag.
  A second press from the same hand within **0.7 s** is synthesised into a real
  double-click at the first click's pixel.
- **Menu clicks bypass the OS mouse** with `ChildWindowFromPointEx`, `BM_CLICK`
  and `LB_ITEMFROMPOINT`, so focus/foreground cannot block them.
- **Flat mode only for mouse simulation**; in VR the panel still moves but
  nothing clicks into the desktop.
- **Menu:** a real, always-on-top window with its own taskbar entry. Nothing
  applies until **Apply**. Controls: VR mode, debug console, hand rotation fix,
  grab debug frame, desktop/window radio pair, window list, immersive scale and
  distance sliders, Apply, Reset layout, Save layout as default, Exit, Close
  menu. The caption X is not always visible in the streamed desktop, so **Close
  menu** is the reliable exit.
- **Hotkeys:** `Ctrl+Alt+M` opens the menu, falling back to `Ctrl+Alt+N` then
  `Ctrl+Shift+M`; the log says which registered. `Ctrl+Alt+V` focuses the panel
  window while the panel capture exists.

### 4.5 Receive side

- **7278 `HMD_STATE`:** `L_HAPTICS R_HAPTICS MODE_VR MODE_3D HMD_FOVX HMD_FOVY`.
  The relay logs mode/FOV and forwards the first two values as haptics.
- **7728 `XSERVER_INPUT` (0.5 only):** `K,<codes>` and `M,<5 booleans>`, plus
  `FORCE_VDWXR_VR,1|0`. Extra listeners with `-extra-ports`; ignored in 0.4.
- **`K` parsing:** Java `Byte.parseByte` semantics, range -128..127; invalid or
  out-of-range is `KEY_NONE`, logged and skipped.
- **`M` parsing:** tolerant by default (`1`, `true`, `T` are true; missing
  trailing values false); `-strict-parse` reproduces
  `Boolean.parseBoolean` (only literal `true`, case-insensitive, is true).
- **Forwarding is opt-in.** `-forward-input` maps keys/mouse to `SendInput` with
  a 50 ms hold, US layout, focused window. Keyboard uses scancodes with an
  extended flag where needed. Without it nothing reaches Windows.
- **Haptics:** the relay maps the value to a millisecond duration at full
  amplitude. The owner reports this feels right, so it is parked; the runtime
  source and the relay mapping are compared in `WIRE_AND_PORTS.md` §5 for the
  next time it is touched.

### 4.6 Diagnostics

- **Build stamp** on line 1 (`__DATE__ __TIME__`).
- **Once-per-second status line:**
  `N pps | hmd=(x, y, z) | last=<button> | modes vr=... 3d=... fov=... haptics=... | lastInput=... | state=... send=...`.
- **`-verbose`:** raw 7278/7728 packets, raw and sent stick values, extension
  list, a wire sample every 5 s, per-stage `loop us/frame`, `main thread cpu`,
  click/route/cursor diagnostics.
- **`-log PATH`:** share-read log, tail-able while the relay runs.
- **Watchdog thread:** logs `watchdog: no frame progress for N s …` when
  `xrWaitFrame` is held by an idle headset or paused stream.
- **Window/capture diagnostics:** `present: game window … attached`, `present:
  game window closed; falling back to the full monitor`, `present: panel window
  closed`, `present: panel reopened "…"`, `present: panel capture failed`.
- **`-dump-frame PATH`:** writes the first composited main-layer frame that
  contains the cursor as a 32-bit BMP, for checking cursor placement.

## 5. Verified defaults (source truth)

Command-line defaults from `Config` (`src/main.cpp:143-200`) and the built-in
rig (`src/main.cpp:905-912`). "Only when a layout flag is given" means the
built-in rig is used until `-screen-*` or `-panel-*` is passed.

| Setting | Default | Notes |
|---|---|---|
| `-xrapi` | `0.5` | 0.4 does not open 7728 and ignores `-extra-ports` |
| `-ip` | `127.0.0.1` | bind and send address |
| `-port-out` | `7872` | tracking |
| `-port-in` | `7278` | HMD_STATE |
| `-port-input` | `7728` | XSERVER_INPUT, 0.5 only |
| `-extra-ports` | none | 0.5 only |
| `-forward-input` | off | maps K/M to `SendInput` |
| `-strict-parse` | off | tolerant M parsing |
| `-space` | `LOCAL` | falls back to LOCAL if STAGE is unavailable |
| `-immersive` / `-sbs` | off | flags `F,F` |
| `-flipX/Y/Z` | off | diagnostic only |
| `-haptics` | **on** | `-no-haptics` disables |
| `-present` | **on** | D3D11 + capture |
| `-game-distance` | **0.40 m** | menu slider 0.25–1.00 m |
| `-game-scale` | **1.0** | menu slider 0.90–1.25; flag range 0.5–2.0 |
| `-screen-distance` | 2.2 m | only when `-screen-*` is used |
| `-screen-fov` | 58° | only when `-screen-*` is used |
| `-capture-gamma` | 1.28 | captures only |
| `-capture-scale` | 0.84 | captures only |
| `-panel` | `auto` | startup candidates: VS Code, OpenCode, Code |
| `-panel-title` | empty | substring match |
| `-panel-distance` | 2.0 m | only when `-panel-*` is used |
| `-panel-width` | 4.8 m | only when `-panel-*` is used |
| `-panel-side` | `center` | only when `-panel-*` is used |
| `-panel-ss` | 1.5 | 1.0–2.0 |
| `-panel-gap` | 0.15 m | only when `-panel-*` is used |
| `-monitor` | 0 | primary |
| `-markers` | on | `-no-markers` hides sprites |
| `-outlines` | off | `-no-outlines` explicit off |
| `-hand-flip-z` | **on** | `-no-hand-flip-z` disables |
| `-low-cpu` | off | sleeps the `xrWaitFrame` spin |
| `-flags-before-suffix` | off | runtime order is suffix then flags |
| `-no-xr` | off | receive-only diagnostic |
| `-no-hotkeys` | off | Ctrl+C still quits |
| `-headless` | auto | requires `XR_MND_headless` |
| `-d3d11` | auto | requires D3D11; presentation default |
| `-verbose` | off | diagnostics |

**Built-in rig:** panel `{0, +0.50, -2.20}`, plane `{0, -0.50, -2.20}`, both
`1.60 × 0.90 m`, facing straight ahead. The `VD2XrAPI05.layout` file, if present,
overrides the panel/plane poses and the saved scale/distance/grab-frame
preferences; explicit `-game-scale`/`-game-distance` win over the file.

## 6. Hard limits, repeated

- XrApi **0.4/0.5 only**; no 0.6/0.7, binary packets, locate spaces, reference
  space definitions, controller definitions or locate requests.
- **The sync pixel is read, not drawn.** AER/SBS are flat per-eye quads; there is
  no per-eye projection, reprojection, lens correction or red-channel frame
  sync. They are a nice-to-have, not a quality stereo compositor.
- **No Android, container, X server, graphics translation or DRM.**
- **No comfort/latency/device frame-time answer.** Those stay on the headset.
- **Virtual Desktop/VDXR only.** The relay refuses a runtime whose name does not
  contain `VirtualDesktopXR` or `VDXR`; `-no-xr` is the only exception.

## 7. Verification checklist for the next headset session

1. Build stamp on line 1 matches the newest source.
2. `OpenXR runtime: "VirtualDesktopXR"`, `VDXR detected: yes`, expected ports.
3. `state=FOCUSED`, steady ~90 pps, `hmd=` moving with the headset.
4. Flat rig appears as two panels; VR chord face-locks and toggles back; no
   double roll when the head turns.
5. Controller markers red left/blue right; trigger/A/B/X/Y and stick clicks
   reach the desktop/panel/menu as documented.
6. Panel auto-picks the first supported editor (VS Code, Cursor, Devin
   Desktop/Windsurf, Trae, Kiro, Antigravity, Zed, OpenCode, VSCodium, Ollama,
   or `-panel-title`). The reopen path is exercised by closing the editor
   **window on the PC** and reopening it, not by an XR action; minimizing is not
   a reliable WGC test. If the editor stays up for the whole session, this path
   is simply not used.
7. Close the captured game window: monitor fallback within ~2 s and the relay
   drops to flat mode instead of leaving a dead immersive view.
8. Use SixDOFinator's A-button cycle to test mono, SBS and AER:
   - flat mode shows the full SBS/living image with no 3D;
   - immersive SBS gives left/right halves at full rate;
   - immersive AER holds each eye's last image;
   - Force Monocular VR left/right shows one eye to both eyes for both AER and
     SBS, chopping the other half;
   - green sync pixel falls back to mono immersive.
9. Menu: Apply gating, Reset/Save enabled only when they change something,
   Force Monocular left/right persistence, Close menu, Exit confirm.
10. Haptics: owner-confirmed working; re-check only if the mapping is changed.
11. 10–15 minute soak with the menu opened/closed and two VR toggles; watch
    memory, pps, watchdog.

## 8. Why it can lower the PC hardware floor

This is a second use case, not a replacement for the device port or for
SteamVR.

- A WinlatorXR XrAPI mod is built for a **Quest 3 SoC under a limited power and
  thermal budget** (and usually through Box64/Wine on device). Running the same
  mod natively on an x86 PC removes that translation layer and gives it more
  power and cooling headroom.
- The mod's render target and effects are already sized for standalone
  hardware, so the PC is not being asked to run a PCVR-resolution,
  SteamVR-composited path.
- The relay itself is thin: tracking + a small UDP packet at ~90 Hz. It removes
  SteamVR/OpenVR and its compositor/layers from the path; Virtual Desktop/VDXR
  supplies the display and compositor.
- The cost that remains is the game's own renderer plus, when presentation is
  on, Windows Graphics Capture and the composition blit. That is the part to
  measure on a weak PC, not the tracking loop or the 5 s panel scan.

**The caveat is presentation.** The relay now splits SBS and holds AER eye
images from the captured window, reading the mod's blue/green sync pixel. It
still does not do per-eye projection, reprojection, lens correction or
red-channel frame sync; the eye images are flat quads. That is enough for a
"nice to have" stereo view, not a quality compositor. The hardware-floor
argument is about the render budget and removed PCVR stack.

Measure the game with PC frame-time tooling (PresentMon or the GPU vendor
overlay) and the relay's own CPU with `-verbose`; do not infer the total from
the relay's log alone.
