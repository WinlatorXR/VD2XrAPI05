# CODE_MAP — where everything lives

**Anchors re-grepped 2026-12-29** against `src/main.cpp` (9,316 lines). Function
names are the stable reference. `Docs/OpenCode/TinselAlpha/` is archival; this
map is current.

## Files

| File | Lines | Role |
|---|---:|---|
| `src/main.cpp` | 9,316 | OpenXR session, D3D11 presentation, WGC capture, SBS/AER presentation, input routing, menu/tray, layout, logging, CLI, self-test, `-analysisMode` tooling |
| `test/test_analysis_mode.ps1` |  | `-no-xr` smoke test for `-analysisMode` files/events/cleanup |
| `src/xrapi.h` / `.cpp` | 132 / 180 | `Packet`, axis/button indices, `XrVersion04` / `XrVersion05` encoder — exact wire format |
| `src/udp.h` / `.cpp` | 61 / 151 | non-blocking Winsock send/receive (`SIO_UDP_CONNRESET` off) |
| `src/input_forward.h` / `.cpp` | 39 / 270 | optional InputAPI `K`/`M` → `SendInput`, US layout, 50 ms hold |
| `src/capture.h` / `.cpp` | 99 / 672 | Windows Graphics Capture (MTA worker + 8 s item timeout + message pump), window enumeration, single-pass multi-title lookup, monitor capture |
| `app.rc`, `assets/icon.ico` + `make_icon.ps1` | — | embedded PC-on-wheels icon (ids 1/32512/101 fallbacks) |
| `build.ps1` / `fetch_openxr.ps1` / `run.cmd` | — | vswhere → pinned OpenXR Loader 1.1.65 → MSBuild Release/x64; own-console launcher with `-log` |
| `test/sniff_xrapi.ps1`, `send_inputapi.ps1`, `send_state.ps1` | — | live packet sniffer; K/M quirk sender; 7278 sender |
| `Release/` | — | shippable folder (exe, `openxr_loader.dll`, `run.cmd`, `README.txt`), **gitignored**, owner-published |
| `Docs/general_wxr/` | — | shared WinlatorXR/XrAPI guidance, **active** |
| `Docs/OpenCode/DeepSeek41Flash/` | — | this **active** agent documentation set |
| `Docs/OpenCode/TinselAlpha/` | — | **archival only** (2026-12-05), do not edit as live |

## `main.cpp` anchors (2026-12-29)

| Line | Symbol | Why it matters |
|---:|---|---|
| 144 | `struct Config` / `g_cfg` | every default; keep `PrintUsage`/`ParseArgs`/`PrintConfig`/README in step |
| 164 | `Config::noPointer` | `-no-pointer` (default off): suppress controller PC mouse/click/wheel only on XrAPI game projection |
| 932–939 | `kDefaultPanelPose/Size`, `kDefaultPlanePose/Size` | 1.60×0.90 m rig at 2.2 m (±0.50 Y) |
| 1078 | `StateName` | XR state status text |
| 1281 | `DestroySessionResources` | session teardown (menu/cursor/grab-dot swapchain cleanup gap still open) |
| 1690 | `PSMain` / capture shader | `pow(gamma) * scale`, default 1.28 / 0.84 |
| 2178 | `LayerCursorUv` / `DrawCursorIntoLayer` | cursor baked into the captured image |
| 2565 | `ReadSyncPixel` | `(5,5)` blue = left eye, green = not stereo |
| 2674 | `EnsureLivingLayer` / `BlitLivingHalf` | AER double-wide living texture |
| 2750 | `UpdateStereoFromCapture` | post-capture stereo state / sync-pixel read / Force Monocular gate |
| 2808 | `UpdateMonoImmersivePose` | mono immersive face-mounted panel at `screenDistance` |
| 2836 | `kPanelCandidates` | one editor priority list for startup + reopen |
| 2857 | `FindPanelWindow` | explicit `-panel-title` wins; list is VS Code, Cursor, Devin Desktop, Windsurf, Trae, Kiro, Antigravity, Zed, OpenCode, VSCodium, Ollama, generic `Code` |
| 2864 | `SetupPresentation` | D3D11 + capture + swapchains |
| 3129 / 3158 | `SaveLayout` / `LoadLayout` | `VD2XrAPI05.layout`: flat/VR rigs, scale/distance, grab-frame, monocular prefs |
| 3274 | `ApplyLayoutForMode` | restore flat vs VR rig |
| 3327 | `SetVrMode` | flat ↔ face-locked switching + layout save/restore |
| 3388 | `SaveCurrentLayoutToFile` | Save layout as default |
| 3417 / 3473 / 3517 | `TryAttachGameWindow` / `TryFallbackToMonitor` / `TryReopenPanel` | capture attach, monitor fallback, 5 s panel reopen |
| 3570 | `PollPresentationCaptures` | capture polling each frame |
| 3603 / 3618 | `SendMouseButtonEx` / `SendWheelFromStick` | controller pointer → Windows input (no global gate; surface routing decides) |
| 3747 / 3761 | `HandEngaged` / `GamePointerBlocked` | `-no-pointer` game-projection-only predicate |
| 3817 | `UpdateSurface` | pointer routing / click-drag / grips; most input bugs live here; `pointerMode` disabled only for blocked game plane |
| 4659 / 4680 | `UpdatePanelInteraction` / `UpdatePlanePointer` | surface entry points; no longer early-return on `-no-pointer` |
| 4708 | `EndFramePresent` | composition-layer assembly (order = draw order; layer budget!) |
| 5402 | `BuildHand` | aim/grip, sticks, analog→buttons, deadzone, loss zeroing |
| 5503 | `BuildFrameData` | `xrLocateViews`, HMD midpoint/IPD/FOV, STAGE altitude sampling |
| 5622 | `BuildPacket` | recenter + hand-roll + normalise → `wxr::Packet` |
| 5736 | `EndFrame` | end frame + presentation dispatch |
| 5885 | `ApplyHaptic` | parked mapping; change only with hardware A/B |
| 5938 | `ProcessStatePacket` | 7278 parse/log/haptics |
| 6031 | `ProcessInputApi` | 7728 `K`/`M` + `FORCE_VDWXR_VR` |
| 6331 | `InitOpenXR` | VDXR name gate, extensions, session creation |
| 6576 | `MainLoop` | ordering: events → chords → capture poll → begin → poses → input → end frame → packet/send |
| 6951 | `PrintUsage` | CLI text (keep in step with `ParseArgs`/README) |
| 7035 | `ParseArgs` | flags |
| 7291 | `PrintConfig` | startup diagnostics, including `controller pointer: game-only` |
| 7349 | `RunSelfTest` | only automated test — extend with any wire change |
| 7504 | `SelectGameWindow` | startup window choice; `-no-picker` default = desktop |
| 7767–7841 | `ScaleToPos` / `PosToScale` / `DistanceToPos` / `MenuSliderClick` / `MenuSliderNudge` | menu sliders |
| 7844–8150 | `WideOf` / `IsTaskbarProgram` / `PopulateChoices` / `RefreshMenuControls` / `ApplyMenuChanges` | menu list/state/apply |
| 8338 | `CreateMenuWindow` | real always-on-top menu window (not modal) |
| 8517 | `OpenMenuWindow` | shows menu window + starts PrintWindow menu quad |
| 8588–8742 | `UpdateMenuGdi` / `StartMenuPanel` / `StopMenuPanel` | menu quad capture |
| 8745 | `ShowNoDisplayTrayMenu` | data-only tray right-click close-or-dismiss popup |
| 8765 | `TrayWndProc` | tray icon callback; right-click/double-click opens menu (or no-display popup) |
| 8785 | `InitTrayIcon` | tray icon + `Ctrl+Alt+M/N/Ctrl+Shift+M` hotkey fallback |
| 8875 | `main` | DPI, args, log, tray, layout, config, sockets, OpenXR, watchdog, loop |

Encoder: `XrVersion04::Encode` / `XrVersion05::Encode` in `src/xrapi.cpp`.
Do not "tidy" the format strings — mixed precision is the runtime's wire.

## Data flow

```
xrWaitFrame -> BuildFrameData (views, aim, grip, actions; STAGE alt 1/s)
            -> dominant hand / UpdateSurface (clicks, grabs, local cursor)
            -> EndFramePresent (WGC -> D3D11 quads -> xrEndFrame)
            -> BuildPacket -> XrVersion04/05::Encode -> UDP 7872
7278 -> ProcessStatePacket -> log + ApplyHaptic
7728 -> queue -> ProcessInputApi -> K/M (forward if enabled) | FORCE_VDWXR_VR
```

`-no-pointer` sets `GamePointerBlocked()` and only turns off `pointerMode` for the
Plane surface when that plane is an XrAPI game projection (captured game window
or explicit game-monitor). Desktop capture, panel, menu, grabs and XrAPI 6DOF
tracking are untouched.

## Invariants (code-level)

- `client0` prefix; no HMD-name token. `HMD_SYNC` integer `%d` 0..255 per sent
  packet. Suffix before flags in 0.5. Normalise every outgoing quaternion; hold
  last pose on loss.
- 0.4 never opens 7728. No `SO_REUSEADDR`.
- New visible quad = new layer; VDXR drops the whole frame over budget.
- Cursor baked into the capture, never a billboard. DPI awareness
  (`PER_MONITOR_AWARE_V2`) set before any window.
- `MODE_VR` never drives presentation (`g_vrMode`, owner-set, does).
- Immersive game plane is display-only (`manipulationAllowed` in
  `UpdateSurface`); only the coding panel is grabbable in VR.
- Sync pixel is read, not drawn; only for game-window captures.

## Common changes

| Task | Where |
|---|---|
| Flag/default | `Config`, `PrintUsage`, `ParseArgs`, `PrintConfig`, root README, `general_wxr/VD2XRAPI05.md` |
| Tracking fields | `BuildHand`, `BuildFrameData`, `BuildPacket`, `xrapi.h` |
| Wire order/precision | `xrapi.cpp` + extend `RunSelfTest` |
| 7278/haptics | `ProcessStatePacket`, `ApplyHaptic` (parked!) |
| 7728 parsing/forwarding | `ProcessInputApi`, `input_forward.cpp` |
| Click/grab routing | `UpdateSurface`, `EndFramePresent`; `GamePointerBlocked()` scopes `-no-pointer` |
| Capture/fallback/panel | `TryAttachGameWindow`, `TryFallbackToMonitor`, `TryReopenPanel`, `FindPanelWindow`, `capture.cpp` |
| Rig defaults / saved prefs | constants `:932–939`; `LayoutPresets` / `SaveLayout` / `LoadLayout` |
| Menu UI | `CreateMenuWindow`, `RefreshMenuControls`, `ApplyMenuChanges` |
| Tray/no-display | `TrayWndProc`, `OpenMenuWindow`, `ShowNoDisplayTrayMenu`, `InitTrayIcon` |

Build: VS2022/v143, x64 Release, C++17 `/W4 /permissive- /MT /O2 /GL /utf-8`,
console subsystem, `_WIN32_WINNT=0x0A00`. Links `openxr_loader.lib`,
`ws2_32.lib`, `d3d11.lib`, `dxgi.lib`, `d3dcompiler.lib`, `windowsapp.lib`.
`/DEBUG` PDB produced, not shipped.
