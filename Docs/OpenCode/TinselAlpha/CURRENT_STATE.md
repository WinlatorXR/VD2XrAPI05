# CURRENT_STATE — VD2XrAPI05 as verified 2026-12-05

## Identity

- `VD2XrAPI05.exe`: Windows x64 console relay. Opens an OpenXR session on
  Virtual Desktop's **VDXR** runtime, reads real head/hand tracking, emits
  **XrAPI 0.4/0.5** UDP to `127.0.0.1:7872` for a mod running as a normal
  desktop window. **[verified]**
- Replaces exactly one thing — the source of the XrAPI packet. No Android,
  no container, no X server, no graphics translation, no sync pixel drawn.
  **[verified]**
- Hard-refuses any runtime whose name lacks `VirtualDesktopXR`/`VDXR`
  (explicit `-no-xr` diagnostic excepted). No silent SteamVR fallback.
  **[verified]**

## Build and self-test — this session [build]

```powershell
powershell -ExecutionPolicy Bypass -File .\build.ps1
.\bin\x64\Release\VD2XrAPI05.exe -selftest
```

- Incremental `build.ps1` run: success, 0 warnings, 0 errors (outputs
  up-to-date).
- **Full rebuild** (`MSBuild /t:Rebuild Release|x64`, VS BuildTools 18):
  all five TUs recompiled/linked, `bin\x64\Release\VD2XrAPI05.exe` +
  `openxr_loader.dll` produced, no warnings/errors in output.
- `-selftest` after the rebuild: **PASS** — V0.4 32 tokens, V0.5 41 tokens,
  `order PASS`, `precision PASS` (pose=3, stick=1, ipd=4, fov=2, sync=0
  decimals), `legacy tail PASS`, `input parsing PASS`, tolerant vs
  `-strict-parse` `M,` behaviour shown line by line, `K,999`/`K,abc` →
  `KEY_NONE`.
- OpenXR SDK 1.1.65 already present under `external/openxr`
  (`fetch_openxr.ps1` no-ops when present). **[verified]**

Not verified by me: anything needing the headset. Presentation, the
L+R grip+stick-click chord, click/drag/double-click routing, menu-in-headset,
AER living-texture hold, panel reopen, and the 10–15 min soak are all
**[owner]**. Haptics feel is owner-confirmed working — not on the open list.

## Git state [verified 2026-12-05]

- HEAD is still the initial commit `1e23853` ("Initial commit": `.gitignore`,
  `LICENSE`, stub README).
- Working tree: `README.md` and `.gitignore` modified; **everything else
  untracked** — `src/`, `test/`, `Docs/`, solution/project, `build.ps1`,
  `fetch_openxr.ps1`, `run.cmd`, `app.rc`, `assets/`, and `external/`
  (the downloaded SDK; see `NEXT_WORK.md` — it is shown as untracked and
  nothing ignores it yet).
- `Release/` is gitignored on purpose (owner publishes manually). Do not
  force-add it — but per owner rule (2026-12-05) **every ready-to-deploy
  build is copied there** (exe + loader dll, hash-verified). **Alpha V0.5
  packaged 2026-12-05**: exe SHA-256 `B9EBEA61…C11C1` (self-test PASS from
  `Release\`), zip `Release\VD2XrAPI05-AlphaV0.5.zip` (SHA-256
  `1B2AF3C4…CD05E`) containing exe + loader dll + `run.cmd` + updated
  `README.txt` (Alpha header, credits, immersive grab rule, no-display
  tray). Test logs kept out of the bundle.
  `bin/`/`obj/` contents are covered by extension ignores
  (`*.exe`, `*.dll`, `*.obj`, `*.pdb`, …); there is no `bin/`/`obj/`
  directory rule, which is fine while only ignored extensions land there.
- No commit was made in this session. Commit boundaries are still an owner
  decision (`NEXT_WORK.md` §5 suggests source+scripts → Docs → ignore rules).

## Defaults — source truth [verified]

From `Config` (`src/main.cpp:144-203`), spot-checked 2026-12-05 against the
root `README.md` table — **they agree**. Essentials:

| Setting | Default |
|---|---|
| `-xrapi` | `0.5` (0.4 closes 7728, ignores `-extra-ports`) |
| ports out/in/input | `7872` / `7278` / `7728`, ip `127.0.0.1` |
| `-forward-input`, `-strict-parse`, `-flipX/Y/Z`, `-immersive`, `-sbs` | off |
| `-space` | `LOCAL` (fallback to LOCAL if STAGE unavailable) |
| `-haptics` | **on** (`-no-haptics` disables) — see parked note in `WIRE_AND_PORTS.md` |
| `-present` | **on** (D3D11 + WGC capture); `-tracking-only`/`-headless` = old relay |
| `-game-distance` / `-game-scale` | `0.40 m` / `1.0` |
| `-screen-distance` / `-screen-fov` | `2.2 m` / `58°` — only when a `-screen-*` flag is passed |
| `-capture-gamma` / `-capture-scale` | `1.28` / `0.84` (captures only) |
| `-panel` | `auto`, priority list at `main.cpp:2838-2851` (see below) |
| `-panel-distance/-width/-side/-gap/-ss` | `2.0 m` / `4.8 m` / `center` / `0.15 m` / `1.5` — placement ones only bite when a `-panel-*` flag is passed |
| `-hand-flip-z` | **on** (`-no-hand-flip-z` disables) |
| `-force-monocular` eye default | right (`monocularEyeIndex = 1`, `main.cpp:181`) |
| `-low-cpu`, `-flags-before-suffix`, `-no-xr`, `-no-hotkeys`, `-verbose` | off |
| `-markers` / `-outlines` | on / off |
| `-no-picker` | **on** (owner change 2026-12-05) — bare launch = whole desktop, no prompt, console or double-click alike; `-picker` opts back into the startup prompt |
| `-no-display` | off — data-only relay (tracking only, headless session); only ever on explicit request (`-tracking-only`/`-headless` aliases), never automatic. Tray icon stays with tooltip "Running VD2XrAPI in non-display mode"; tray right-click offers only Close-or-dismiss |

**Built-in rig** (`main.cpp:931-938`): panel `{0, +0.50, -2.20}`, plane
`{0, -0.50, -2.20}`, both `1.60 × 0.90 m`, straight ahead. A saved
`VD2XrAPI05.layout` overrides poses/prefs; explicit
`-game-scale`/`-game-distance` win over the file. **[verified]**

**Panel auto-pick** — one list, startup and 5 s reopen share it
(`FindPanelWindow`, `main.cpp:2856`; list at `:2838`): VS Code, Cursor,
Devin Desktop, Windsurf, Trae, Kiro, Antigravity, Zed, OpenCode, VSCodium,
Ollama, generic `Code` last. Explicit `-panel-title` overrides. One panel
at a time; first match stays until its window closes. **[verified]**
(The archival `DeepSeek41Flash/CURRENT_STATE.md` §5 table row naming only
"VS Code, OpenCode, Code" is stale — see `DOC_DRIFT.md`.)

## Behaviour in one screen

- One loop, no socket thread. `PollSockets` queues raw datagrams (cap 256,
  ≤64/frame); `ConsumeInputs`/`ProcessInputApi` parse on the main thread. **[verified]**
- Send rate capped ~90 Hz (11 ms); `HMD_SYNC` increments per *sent* packet,
  wraps 0..255, integer `%d`. **[verified]**
- HMD pose = midpoint of `xrLocateViews` eyes; IPD = eye distance (fallback
  `0.063`); FOV in **degrees** (fallback 90/90). Hands: aim pose for 0.4,
  grip quaternion for 0.5 suffix (aim fallback). Quaternions normalised
  unconditionally; degenerate → identity. Tracking loss holds last pose,
  zeroes that hand's buttons/sticks, logs ≤ once/2 s. **[verified]**
- `R` = software recenter (yaw+XZ origin, height unchanged). Hand-roll fix
  is packet-only; markers/grabs use raw orientation. **[verified]**
- Presentation (default on): D3D11 session + Windows Graphics Capture
  (never Desktop Duplication — VD already holds it). Flat rig default;
  VR/face-locked is owner-chosen (menu, chord, or `FORCE_VDWXR_VR,1`),
  follows yaw/pitch, **no head roll**; `MODE_VR` is logged only and never
  drives it. `MODE_3D` picks content: SBS halves / AER double-wide living
  texture + `(5,5)` eye read / mono immersive ~2 m. Force Monocular VR
  (menu, persisted) shows one eye to both in immersive AER/SBS. **[verified]**
  **Immersive manipulation rule** (owner fix 2026-12-05): in VR mode the
  game plane is display-only — grips cannot grab/push/scale/turn it
  (`manipulationAllowed` in `UpdateSurface`); size/distance are menu-only.
  The coding panel remains grabbable in immersive; flat mode unchanged.
  Clicks/scroll on the mono-immersive plane still work. **[verified code;
  headset retest pending]**
- Input routing: dominant hand owns the cursor (changes only on explicit
  action, never mid-drag); priority menu > panel > desktop/plane, nearer
  wins between panel/plane; grip gates that hand's PC input; 1.5 cm
  click-vs-drag arming, 0.7 s same-hand double-click synthesis; mouse sim
  is flat-mode only. **[verified]** (field behaviour **[owner]**)
- Layers are scarce: VDXR rejected 12 with `XR_ERROR_LAYER_LIMIT_EXCEEDED`;
  every quad incl. back-face twins counts. Cursor is **baked into** the
  captured image, not a billboard. **[verified]**

## Diagnostics

- Line 1: build stamp. 1 s status line (`N pps | hmd=… | last=… | modes … |
  state=…`). `-verbose`: raw 7278/7728, raw/sent sticks, `loop us/frame`,
  `main thread cpu`. `-log PATH` is share-read (`Get-Content -Wait` works).
  Watchdog logs `xrWaitFrame` holds (idle headset). `-dump-frame` writes the
  cursor-bearing composited BMP. **[verified]**

## Why it lowers the PC floor (and its caveat)

A Quest-targeted XrAPI mod run natively on PC skips Box64/Wine and the
SteamVR stack; the mod's render budget is already standalone-sized and the
relay is a ~90 Hz tracking packet. Caveat is presentation: AER/SBS here are
flat per-eye quads read from a captured window — no projection, reprojection,
lens correction or red-channel sync. Measure game cost with PresentMon/GPU
overlay; measure relay cost with `-verbose`; do not infer one from the other.
**[spec]** (see `general_wxr/DEVELOPMENT_ADVICE.MD`)
