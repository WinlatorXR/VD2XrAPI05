# CODE_MAP — where everything lives

**Source as of 2026-12-02.** `main.cpp` is deliberately monolithic: it is the
whole presentation/UI/input application, not just the relay. Approximate line
ranges are given so a change can be placed without reading all 7,500 lines.

## 1. Files

| File | Lines | Role |
|---|---:|---|
| `src/main.cpp` | ~8,000 | OpenXR session, D3D11 presentation, WGC capture, SBS/AER presentation, input routing, menu/tray, layout, logging, CLI, self-test |
| `src/xrapi.h` | 110 | `Packet`, axis/button indices, `XrVersion04`/`XrVersion05` declarations |
| `src/xrapi.cpp` | 155 | exact 0.4/0.5 encoder, mixed precision, `client0`, suffix/flags |
| `src/udp.h` / `udp.cpp` | 48 / 121 | non-blocking Winsock sender/receiver; `SIO_UDP_CONNRESET` disabled |
| `src/input_forward.h` / `.cpp` | 30 / 241 | optional InputAPI `K`/`M` → `SendInput`, US layout, 50 ms hold |
| `src/capture.h` / `.cpp` | 73 / ~475 | Windows Graphics Capture, window enumeration, single-pass multi-title lookup, monitor capture |
| `app.rc` | — | icon resource; id 1, with fallbacks 32512/101 in code |
| `assets/icon.ico` | — | PC-on-wheels icon; `assets/make_icon.ps1` redraws it |
| `build.ps1` | — | vswhere → `fetch_openxr.ps1` → MSBuild Release/x64 |
| `fetch_openxr.ps1` | — | pins OpenXR Loader 1.1.65 into `external/openxr` |
| `run.cmd` | — | starts the exe in its own console with `-log` |
| `test/sniff_xrapi.ps1` | — | bind 7872, print token count/HMD/sync/flags/precision |
| `test/send_inputapi.ps1` | — | send `K,50,38`, `M,...`, bad-code cases to 7728 |
| `test/send_state.ps1` | — | send haptics/modes/FOV to 7278 |
| `Release/` | — | ready-to-ship exe, loader, `run.cmd`, user `README.txt` |
| `Docs/general_wxr/` | — | shared WinlatorXR/XrAPI guidance, copied from the family |
| `Docs/OpenCode/DeepSeek41Flash/` | — | this live agent documentation set |

## 2. `main.cpp` section map

Line numbers are approximate anchors; function names are the stable reference.

| Lines | Section | Key symbols |
|---:|---|---|
| 1–92 | Header comment, includes, platform macros, forward declarations | `PumpTrayMessages`, `OpenMenuWindow`, `ToggleMenuWindow` |
| 93–139 | Constants and loop profile | `kStickThreshold=0.7`, `kStickDeadzone=0.15`, `kSyncWrap=256`, `kSendIntervalMs=11` |
| 143–202 | `Config` and `g_cfg` | every command-line default |
| 204–420 | Logging, string/number parsing, byte/bool quirks | `Log`, `VLog`, `ParseSignedByte`, `ParseTolerantBool`, `ParseStrictBool` |
| 421–700 | Pose/vector math, ray/quad intersection, flips, recenter, yaw | `NormalizeQuat`, `QuatRotate`, `IntersectPanel`, `IntersectPlane`, `ApplyFlips`, `ApplyRecenter` |
| 700–960 | Action structs, hand/frame state, presentation globals, layout globals | `HandActions`, `HandFrame`, `FrameData`, `g_vrMode`, `g_dominantHand` |
| 1000–1230 | XrResult text, action set and bindings, action spaces | `CheckXr`, `CreateHandActions`, `CreateActions`, `CreateActionSpace` |
| 1233–1608 | Session resource destruction, reference spaces, D3D11 device, dummy swapchain | `DestroySessionResources`, `CreateSpaces`, `CreateD3D11Device`, `CreateSwapchain` |
| 1609–2483 | Blit/shader pipeline, marker/laser/cursor/grab textures, floor texture, cursor/outline baking, BMP dump | `InitBlitPipeline`, `CreateMarkerTexture`, `DrawCursorIntoLayer`, `DrawOutlineIntoLayer`, `CreateFloorTexture`, `WriteBmp32` |
| 2425–2900 | Layer acquire/blit, sync-pixel read, AER living texture, mono immersive pose, panel lookup, presentation setup, swapchain sizing, initial layout | `AcquireBlitRelease`, `ReadSyncPixel`, `EnsureLivingLayer`, `UpdateStereoFromCapture`, `UpdateMonoImmersivePose`, `FindPanelWindow`, `SetupPresentation` |
| 2752–3037 | Layout file, VR/flat presets, mode switching, reset/save | `SaveLayout`, `LoadLayout`, `PlacePanelForVr`, `SetVrMode`, `ResetLayoutToDefault` |
| 3038–3360 | Capture attach/fallback/reopen, window switching, capture geometry logging | `TryAttachGameWindow`, `TryFallbackToMonitor`, `TryReopenPanel`, `SwitchMainCapture` |
| 3360–4250 | Pointer routing, click/drag/double-click, grip gating, two-hand manipulation | `HandEngaged`, `UpdateSurface`, `UpdatePlanePointer`, `MenuSliderClick` |
| 4251–4664 | Composition: back faces, floor, plane/panel/menu quads, grab dots/frame, markers/lasers | `AddBackFace`, `EndFramePresent` |
| 4665–5235 | Session creation, event polling, pose read, frame build, packet build | `CreateSession`, `PollEvents`, `BuildHand`, `BuildFrameData`, `BuildPacket` |
| 5236–5750 | EndFrame, haptics, 7278/7728 processing, status line, console keys | `EndFrame`, `ApplyHaptic`, `ProcessStatePacket`, `ProcessInputApi`, `HandleConsoleKeys` |
| 5804–6048 | OpenXR init and VDXR check, receiver sockets, shutdown, main loop entry | `InitOpenXR`, `OpenReceivers`, `Shutdown`, `MainLoop` |
| 6049–6418 | The loop: events, recreate, chords, presentation, builds, send, pacing | `MainLoop` |
| 6423–6800 | CLI usage/parse/config print | `PrintUsage`, `ParseArgs`, `PrintConfig` |
| 6802–6925 | Encoder and parser self-test | `RunSelfTest` |
| 6926–7216 | Window picker, console allocation, tray helpers, icon loading | `SelectGameWindow`, `EnsureVisibleConsole`, `LoadAppIcon`, `ShowTrayBalloon` |
| 7218–7566 | Menu sliders, labels, window choices, control refresh/apply | `ScaleToPos`, `RefreshMenuControls`, `ApplyMenuChanges` |
| 7568–8115 | Menu window creation, confirmation, panel capture, tray | `CreateMenuWindow`, `MenuWndProc`, `StartMenuPanel`, `TrayWndProc` |
| 8213–end | `main`: DPI, args, log, tray, layout load, config, sockets, OpenXR, watchdog, loop | `main` |

## 3. The functions that matter most

| Function | Why it matters |
|---|---|
| `BuildHand` (`~4902`) | Reads aim/grip pose, sticks, analog trigger/grip, buttons; applies deadzone and loss zeroing. Change tracking semantics here. |
| `BuildFrameData` (`~5003`) | `xrLocateViews`, HMD midpoint, IPD/FOV, STAGE altitude sampling, then both hands. |
| `BuildPacket` (`~5122`) | Frame → `Packet`: recenter, optional hand roll, normalise, 29 axes, 19 buttons, suffix. Change what the mod receives here. |
| `XrVersion04::Encode` / `XrVersion05::Encode` (`xrapi.cpp`) | Exact wire token order and precision. Do not "clean up" the formats. |
| `EndFramePresent` (`~4274`) | Builds the composition-layer list, flat vs face-locked, floor, panel, menu, cue sprites, back faces. |
| `FindPanelWindow` (`~2856`) | The one editor lookup: explicit `-panel-title`, otherwise the priority list (VS Code, Cursor, Devin Desktop/Windsurf, Trae, Kiro, Antigravity, Zed, OpenCode, VSCodium, Ollama, Code). Used by startup and the 5 s reopen scan. |
| `FindFirstWindowByTitles` (`capture.cpp`) | One `EnumWindows` pass for the whole candidate list, so the periodic re-search is cheap. |
| `ReadSyncPixel` (`~2564`) | Reads `(5,5)` from the captured game window; blue = left, green = not stereo. |
| `EnsureLivingLayer` / `BlitLivingHalf` (`~2673`) | AER's double-wide living SBS texture, one half per eye, updated only for the active eye. |
| `UpdateStereoFromCapture` (`~2749`) | Called after the main capture poll; sets `g_effectiveStereo`, reads the sync pixel, updates the AER half. |
| `UpdateMonoImmersivePose` (`~2807`) | The `MODE_3D=0` immersive panel at ~2 m, with laser/mouse interactions. |
| `StereoImmersiveActive` | Hides the coding panel/helpers and disables their laser routing in AER/SBS immersive. |
| `UpdateSurface` (`~3417`) | The routing/clicks/grabs state machine. Most input bugs live here. |
| `ProcessStatePacket` (`~5412`) | 7278 parse, mode/FOV logging, haptics. Change haptic semantics here. |
| `ProcessInputApi` (`~5504`) | 7728 `K`/`M` and `FORCE_VDWXR_VR`. |
| `MainLoop` (`~6049`) | Ordering matters: chords → capture polling → begin frame → poses → input → end frame → packet/send. |
| `InitOpenXR` (`~5804`) | Runtime name check, extension checks, session creation; the hard VDXR gate. |
| `ParseArgs` (`~6499`) | Every flag and default. Keep it in step with `PrintUsage` and the README. |
| `RunSelfTest` (`~6802`) | The only automated test. Extend it when changing the wire. |

## 4. Data flow in one page

```
xrWaitFrame
  -> BuildFrameData
       xrLocateViews          HMD midpoint, IPD, FOV
       xrLocateSpace (aim)    hand 0.4 pose
       xrLocateSpace (grip)   hand 0.5 suffix
       xrSyncActions          sticks/buttons
       RefreshStageOffset     altitude, once/sec
  -> g_dominantHand / UpdateSurface / UpdatePlanePointer
       real cursor, clicks, drags, grabs, panel moves
  -> EndFramePresent
       WGC captures -> D3D11 textures -> quad layers -> xrEndFrame
  -> BuildPacket
       recenter, hand roll, normalise, axes/buttons/suffix
  -> XrVersion04/05::Encode
       mixed precision ASCII, client0 ... flags
  -> UdpSender -> 127.0.0.1:7872
```

At the same time:

```
7278 datagram -> ProcessStatePacket -> mode/FOV log + ApplyHaptic
7728 datagram -> EnqueueInput -> ConsumeInputs -> ProcessInputApi
                                   -> K/M parse (forward if enabled)
                                   -> FORCE_VDWXR_VR -> SetVrMode
```

## 5. Invariants, in code terms

- **`client0` prefix** is emitted by `AppendBase`; parsers must match it as a
  prefix. There is no HMD-name token.
- **`HMD_SYNC` is `%d`**, `0..255`, incremented per successful send. It is not
  a float. `FormatSync` guarantees no decimal point.
- **Mixed precision is deliberate:** poses `%.3f`, sticks `%.1f`, IPD `%.4f`,
  FOV `%.2f`, suffix `%.3f`, sync `%d`.
- **Suffix before flags** in 0.5. `-flags-before-suffix` exists only for a
  parser written against the old brief's literal order.
- **Normalise every outgoing quaternion**, and never send `0,0,0,0`.
- **Hold the last good pose** on loss; never zero.
- **The 0.4 encoder does not open 7728** and ignores `-extra-ports`.
- **One receive-port owner.** `SO_REUSEADDR` is not set; a bind failure is
  logged as a configuration error.
- **A new visible quad is a new composition layer.** Count them before adding
  sprites; VDXR drops the whole frame when over the limit.
- **The cursor is baked into the image**, not a separate layer; changing that
  reintroduces drift between the cursor and the click point.
- **DPI awareness is set before any window** (`PER_MONITOR_AWARE_V2`). Removing
  it makes every click land at 1/scale on a scaled display.

## 6. Common changes and where they go

| Task | File / function |
|---|---|
| Add/change a flag | `Config`, `PrintUsage`, `ParseArgs`, `PrintConfig`; then the README |
| Change tracking fields | `BuildHand`, `BuildFrameData`, `BuildPacket`, `xrapi.h` indices |
| Change wire order/precision | `xrapi.cpp` only; extend `RunSelfTest` |
| Change 7278 handling / haptics | `ProcessStatePacket`, `ApplyHaptic` |
| Change 7728 parsing/forwarding | `ProcessInputApi`, `input_forward.cpp` |
| Change click/grab routing | `UpdateSurface`, `UpdatePlanePointer`, `EndFramePresent` |
| Change capture/fallback | `TryAttachGameWindow`, `TryFallbackToMonitor`, `TryReopenPanel`, `FindPanelWindow`, `FindFirstWindowByTitles`, `capture.cpp` |
| Change menu layout | `CreateMenuWindow`, `RefreshMenuControls`, `ApplyMenuChanges` |
| Change rig defaults | `kDefaultPanelPose` / `kDefaultPanelSize` / `kDefaultPlanePose` / `kDefaultPlaneSize` |
| Change saved preferences | `LayoutPresets`, `SaveLayout`, `LoadLayout` |
| Change diagnostics | `LogV`, `VLog`, `PrintStatsIfDue`, `LogLoopProfileIfDue` |

## 7. Build configuration worth knowing

- Visual Studio 2022, **v143** toolset, **x64**, **Release**.
- C++17, `/W4`, `/permissive-`, `/MT`, `/O2`, `/GL`, `/utf-8`.
- `_WIN32_WINNT=0x0A00`, `WIN32_LEAN_AND_MEAN`, `NOMINMAX`.
- Console subsystem (`/SUBSYSTEM:CONSOLE`); `EnsureVisibleConsole()` gives it a
  taskbar entry even when launched by a parent with no console.
- `/DEBUG` and a PDB are produced in Release; the PDB is not shipped.
