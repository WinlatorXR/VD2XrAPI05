# CODE_MAP — where things live (anchors grepped 2026-12-05)

`main.cpp` is deliberately monolithic (~8,900 lines): session, presentation,
capture glue, input routing, menu/tray, layout, CLI and self-test all live
there. Line numbers below were grepped on 2026-12-05; function names are the
stable reference. (The archival map's ranges predate the AER/SBS work and
have drifted; trust these.)

## Files

| File | Lines | Role |
|---|---:|---|
| `src/main.cpp` | 8,929 | everything app-level (below) |
| `src/xrapi.h` / `.cpp` | 132 / 180 | `Packet`, indices, `XrVersion04`/`05` encoder — exact wire |
| `src/udp.h` / `.cpp` | 61 / 151 | non-blocking Winsock send/recv (`SIO_UDP_CONNRESET` off) |
| `src/input_forward.h` / `.cpp` | 39 / 270 | InputAPI `K`/`M` → `SendInput` (opt-in) |
| `src/capture.h` / `.cpp` | 99 / 551 | WGC capture, window enumeration, `FindFirstWindowByTitles` |
| `app.rc`, `assets/icon.ico` (+`make_icon.ps1`) | — | embedded PC-on-wheels icon |
| `build.ps1` / `fetch_openxr.ps1` / `run.cmd` | — | vswhere → pinned OpenXR 1.1.65 → MSBuild; own-console launcher with `-log` |
| `test/sniff_xrapi.ps1`, `send_inputapi.ps1`, `send_state.ps1` | — | live-packet sniffer; K/M quirk sender; 7278 sender |
| `Release/` | — | shippable bundle, **gitignored**, owner-published |
| `external/openxr/` | — | downloaded SDK (generated; currently untracked — see NEXT_WORK) |

## `main.cpp` anchors (2026-12-05)

| Line | Symbol | Why it matters |
|---:|---|---|
| 144 | `struct Config` / `g_cfg` | every default; keep `PrintUsage`/`ParseArgs`/README in step |
| 931–938 | `kDefaultPanelPose/Size`, `kDefaultPlanePose/Size` | 1.60×0.90 m rig at 2.2 m (±0.50 Y) |
| 2564 | `ReadSyncPixel` | `(5,5)` blue=left / green=not-stereo |
| 2838 / 2856 | `kPanelCandidates`, `FindPanelWindow` | one editor list for startup + reopen; `-panel-title` wins |
| 2863 | `SetupPresentation` | D3D11 + capture + swapchains |
| 3128 / 3157 | `SaveLayout` / `LoadLayout` | `VD2XrAPI05.layout`: flat+VR rigs, scale/distance, grab-frame, monocular prefs |
| 3326 | `SetVrMode` | flat ↔ face-locked switching + layout save/restore |
| 3803 | `UpdateSurface` | pointer routing / click-drag / grips — most input bugs live here |
| 4679 | `EndFramePresent` | composition-layer assembly (order = draw order; count layers!) |
| 5373 | `BuildHand` | aim/grip/sticks/analog→buttons, deadzone, loss zeroing |
| 5474 | `BuildFrameData` | `xrLocateViews` HMD midpoint/IPD/FOV, STAGE altitude sampling |
| 5593 | `BuildPacket` | recenter → hand-roll → normalise → `Packet` |
| 5856 | `ApplyHaptic` | **parked mapping** — change only with hardware A/B |
| 5909 | `ProcessStatePacket` | 7278 parse/log/haptics |
| 6002 | `ProcessInputApi` | 7728 `K`/`M` + `FORCE_VDWXR_VR` |
| 6302 | `InitOpenXR` | VDXR name gate, extensions, session |
| 6547 | `MainLoop` | ordering: events → chords → capture poll → begin → poses → input → present → packet/send |
| 6998 | `ParseArgs` | flags (pair with `PrintUsage` + README) |
| 7301 | `RunSelfTest` | only automated test — extend with any wire change |

Encoder: `XrVersion04::Encode` / `XrVersion05::Encode` in `src/xrapi.cpp`.
Do not "tidy" the format strings — mixed precision is the runtime's wire.

## Data flow

```
xrWaitFrame → BuildFrameData (views, aim, grip, actions; STAGE alt 1×/s)
            → UpdateSurface (dominant hand, clicks/grabs, real cursor)
            → EndFramePresent (WGC → D3D11 quads → xrEndFrame)
            → BuildPacket → XrVersion04/05::Encode → UDP 7872
7278 → ProcessStatePacket → log + ApplyHaptic
7728 → queue → ProcessInputApi → K/M (forward if enabled) | FORCE_VDWXR_VR
```

## Invariants (code-level)

- `client0` prefix; no HMD-name token. `HMD_SYNC` `%d` 0..255 per sent packet.
- Suffix before flags in 0.5. Normalise every outgoing quat; hold last pose.
- 0.4 never opens 7728. No `SO_REUSEADDR`.
- New visible quad = new layer; VDXR drops the whole frame over budget.
- Cursor baked into capture, never a billboard. DPI awareness
  (`PER_MONITOR_AWARE_V2`) set before any window — removing it offsets
  every click by 1/scale.
- `MODE_VR` never drives presentation (`g_vrMode`, owner-set, does).

## Common changes

| Task | Where |
|---|---|
| Flag/default | `Config`, `PrintUsage`, `ParseArgs`, `PrintConfig`, root README |
| Tracking fields | `BuildHand`, `BuildFrameData`, `BuildPacket`, `xrapi.h` |
| Wire order/precision | `xrapi.cpp` + extend `RunSelfTest` |
| 7278/haptics | `ProcessStatePacket`, `ApplyHaptic` (parked!) |
| 7728 parsing/forwarding | `ProcessInputApi`, `input_forward.cpp` |
| Click/grab routing | `UpdateSurface`, `EndFramePresent` |
| Capture/fallback/panel | `TryAttachGameWindow`, `TryFallbackToMonitor`, `TryReopenPanel`, `FindPanelWindow`, `capture.cpp` |
| Rig defaults / saved prefs | constants `:931-938`; `LayoutPresets`/`SaveLayout`/`LoadLayout` |
| Menu UI | `CreateMenuWindow`, `RefreshMenuControls`, `ApplyMenuChanges` |

Build: VS2022 v143, x64 Release, C++17 `/W4 /permissive- /MT /O2 /GL /utf-8`,
console subsystem, `_WIN32_WINNT=0x0A00`. Links `openxr_loader.lib`,
`ws2_32.lib`, `d3d11.lib`, `dxgi.lib` (+ `d3dcompiler`/`windowsapp` per
project). `/DEBUG` PDB produced, not shipped.
