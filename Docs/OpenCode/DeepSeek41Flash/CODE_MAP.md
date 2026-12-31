# CODE_MAP — where everything lives

**Anchors re-grepped 2026-12-31** against `src/main.cpp` (10,297 lines). Function
names are the stable reference. `Docs/OpenCode/TinselAlpha/` is archival; this
map is current.

## Files

| File | Lines | Role |
|---|---:|---|
| `src/main.cpp` | 10,297 | OpenXR session, D3D11 presentation, WGC capture, SBS/AER presentation, input routing, menu/tray, layout, logging, CLI, self-test, `-analysisMode` tooling |
| `test/test_analysis_mode.ps1` |  | `-no-xr` smoke test for `-analysisMode` files/events/cleanup |
| `src/xrapi.h` / `.cpp` | 132 / 180 | `Packet`, axis/button indices, `XrVersion04` / `XrVersion05` encoder — exact wire format |
| `src/udp.h` / `.cpp` | 61 / 151 | non-blocking Winsock send/receive (`SIO_UDP_CONNRESET` off) |
| `src/input_forward.h` / `.cpp` | 47 / 269 | optional InputAPI `K`/`M` -> `SendInput`, US layout; keys 50 ms hold, mouse buttons level state |
| `src/capture.h` / `.cpp` | 99 / 699 | Windows Graphics Capture (MTA worker + 8 s item timeout + message pump, shared timeout state), window enumeration, single-pass multi-title lookup, monitor capture, frame-pool resize |
| `app.rc`, `assets/icon.ico` + `make_icon.ps1` | — | embedded PC-on-wheels icon (ids 1/32512/101 fallbacks) |
| `build.ps1` / `fetch_openxr.ps1` / `run.cmd` | — | vswhere → pinned OpenXR Loader 1.1.65 → MSBuild Release/x64; own-console launcher with `-log` |
| `test/sniff_xrapi.ps1`, `send_inputapi.ps1`, `send_state.ps1` | — | live packet sniffer; K/M quirk sender; 7278 sender |
| `Release/` | — | shippable folder (exe, `openxr_loader.dll`, `run.cmd`, `README.txt`), **gitignored**, owner-published |
| `Docs/general_wxr/` | — | shared WinlatorXR/XrAPI guidance, **active** |
| `Docs/OpenCode/DeepSeek41Flash/` | — | this **active** agent documentation set |
| `Docs/OpenCode/TinselAlpha/` | — | **archival only** (2026-12-05), do not edit as live |

## `main.cpp` anchors (2026-12-31)

| Line | Symbol | Why it matters |
|---:|---|---|
| 144 | `struct Config` / `g_cfg` | every default; keep `PrintUsage`/`ParseArgs`/`PrintConfig`/README in step |
| 164 | `Config::noPointer` | `-no-pointer` (default off): in face-locked VR, suppress controller PC mouse/click/wheel only on XrAPI game projection |
| 988–995 | `kDefaultPanelPose/Size`, `kDefaultPlanePose/Size` | 1.60×0.90 m rig at 2.2 m (±0.50 Y) |
| 1134 | `StateName` | XR state status text |
| 1337 | `DestroySessionResources` | session teardown (menu/cursor/grab-dot swapchain cleanup gap still open) |
| 1749 | `PSMain` / capture shader | `pow(gamma) * scale`, default 1.28 / 0.84 |
| 2234 / 2266 | `LayerCursorUv` / `DrawCursorIntoLayer` | cursor baked into the captured image |
| 2502 / 2519 / 2539 | `PngCrc32` / `PngAdler32` / `WritePng32` | atomic PNG writer for `-analysisMode` frames |
| 2617 / 3166 | `DumpLayerImage` / `AcquireBlitRelease` | layer dump + frame-request/stall evidence hooks |
| 2844 / 2919 / 2945 / 3054 / 3137 | `StartNextFrameRequest` / `InitFrameRequests` / `ParseFrameRequestText` / `PollFrameRequest` / `CleanupFrameRequests` | queued request/manifest lifecycle |
| 3405 | `ReadSyncPixel` | `(5,5)` blue = left eye, green = not stereo |
| 3471 / 3514 | `BlitLivingHalf` / `EnsureLivingLayer` | AER double-wide living texture (resizes with capture) |
| 3590 | `UpdateStereoFromCapture` | post-capture stereo state / sync-pixel read / Force Monocular gate |
| 3650 | `UpdateMonoImmersivePose` | mono immersive head-fixed panel, mod FOV preferred, `screenDistance` |
| 3696 | `kPanelCandidates` | one editor priority list for startup + reopen |
| 3714 | `FindPanelWindow` | explicit `-panel-title` wins; list is VS Code, Cursor, Devin Desktop, Windsurf, Trae, Kiro, Antigravity, Zed, OpenCode, VSCodium, Ollama, generic `Code` |
| 3721 | `SetupPresentation` | D3D11 + capture + swapchains |
| 3986 / 4015 | `SaveLayout` / `LoadLayout` | `VD2XrAPI05.layout`: flat/VR rigs, scale/distance, grab-frame, monocular prefs |
| 4131 | `ApplyLayoutForMode` | restore flat vs VR rig |
| 4186 | `SetVrMode` | flat ↔ face-locked switching + layout save/restore |
| 4249 | `SaveCurrentLayoutToFile` | Save layout as default |
| 4278 / 4339 / 4385 | `TryAttachGameWindow` / `TryFallbackToMonitor` / `TryReopenPanel` | capture attach, monitor fallback, 5 s panel reopen |
| 4444 | `PollPresentationCaptures` | capture polling + main swapchain resize when capture size changes |
| 4537 / 4552 | `SendMouseButtonEx` / `SendWheelFromStick` | controller pointer → Windows input (surface routing decides) |
| 4681 / 4697 | `HandEngaged` / `GamePointerBlocked` | `-no-pointer` game-projection + face-locked-VR predicate |
| 4753 | `UpdateSurface` | pointer routing / click-drag / grips; most input bugs live here; `pointerMode` disabled only for blocked game plane |
| 5595 / 5616 | `UpdatePanelInteraction` / `UpdatePlanePointer` | surface entry points; no longer early-return on `-no-pointer` |
| 5644 | `EndFramePresent` | composition-layer assembly (order = draw order; layer budget!) |
| 6337 | `BuildHand` | aim/grip, sticks, analog→buttons, deadzone, loss zeroing |
| 6438 | `BuildFrameData` | `xrLocateViews`, HMD midpoint/IPD/FOV, STAGE altitude sampling |
| 6557 | `BuildPacket` | recenter + hand-roll + normalise → `wxr::Packet` |
| 6671 | `EndFrame` | end frame + presentation dispatch |
| 6820 | `ApplyHaptic` | parked mapping; change only with hardware A/B |
| 6873 | `ProcessStatePacket` | 7278 parse/log/haptics |
| 6971 | `ProcessInputApi` | 7728 `K`/`M` + `FORCE_VDWXR_VR` |
| 7128 / 7157 / 7267 | `UpdateStatus` / `PrintStatsIfDue` / `WriteAnalysisStatusIfDue` | status line + analysis status/manifest data |
| 7509 | `InitOpenXR` | VDXR name gate, extensions, session creation |
| 7762 | `MainLoop` | ordering: events → chords → capture poll → begin → poses → input → end frame → packet/send |
| 8140 | `PrintUsage` | CLI text (keep in step with `ParseArgs`/README) |
| 8227 | `ParseArgs` | flags |
| 8521 | `PrintConfig` | startup diagnostics, including `controller pointer: game-only` |
| 8582 | `RunSelfTest` | only automated test — extend with any wire change |
| 8780 | `SelectGameWindow` | startup window choice; `-no-picker` default = desktop |
| 9063–9138 | `ScaleToPos` / `PosToScale` / `DistanceToPos` / `MenuSliderClick` / `MenuSliderNudge` | menu sliders |
| 9140–9613 | `WideOf` / `IsTaskbarProgram` / `PopulateChoices` / `RefreshMenuControls` / `ApplyMenuChanges` | menu list/state/apply |
| 9614 | `CreateMenuWindow` | real always-on-top menu window (not modal) |
| 9793 | `OpenMenuWindow` | shows menu window + starts PrintWindow menu quad |
| 9840 | `ToggleMenuWindow` | menu chord entry point |
| 9864 / 9949 / 10005 | `UpdateMenuGdi` / `StartMenuPanel` / `StopMenuPanel` | menu quad capture |
| 10021 | `ShowNoDisplayTrayMenu` | data-only tray right-click close-or-dismiss popup |
| 10041 | `TrayWndProc` | tray icon callback; right-click/double-click opens menu (or no-display popup) |
| 10061 | `InitTrayIcon` | tray icon + `Ctrl+Alt+M/N/Ctrl+Shift+M` hotkey fallback |
| 10151 | `main` | DPI, args, log, tray, layout, config, sockets, OpenXR, watchdog, loop |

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
or explicit game-monitor) **and the relay is in face-locked VR mode** (`g_vrMode`);
flat/2D panel mode keeps the controller pointer usable. Desktop capture, panel,
menu, grabs and XrAPI 6DOF tracking are untouched.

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
