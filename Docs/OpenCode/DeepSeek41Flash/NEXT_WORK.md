# NEXT_WORK — owner headset pass, parked items, cleanup

Updated 2026-12-31. `Docs/OpenCode/DeepSeek41Flash/` and `Docs/general_wxr/`
are active; `Docs/OpenCode/TinselAlpha/` is archival only.

## 1. Owner-only headset verification (the real gate) [owner]

Use the checklist in `CURRENT_STATE.md` §7. Minimum session:

1. Build stamp, VDXR detected, expected ports, `state=FOCUSED`, ~90 pps.
2. Flat rig and VR chord; no double-roll on head turn; immersive game plane
   display-only, coding panel still grabbable.
3. Markers red-left/blue-right; trigger/A/B/X/Y/stick reach desktop, panel and
   menu; click vs drag vs double-click feel; grip gating.
4. **`-no-pointer` scoped check:** launch with `-no-pointer`; log must say
   `controller pointer: game-only (-no-pointer; game projection blocked, relay
   UI/desktop/tray still interactive)`. In desktop capture, controller
   right-click on the captured Windows notification-area relay tray icon must
   still open the menu/window picker; in **face-locked VR mode** with a captured
   game window, controller pointer/click/scroll into the game plane is ignored
   while the editor panel, relay menu, desktop/tray (on fallback) and all VR UI
   routing still work. In flat/2D panel mode the controller pointer must remain
   usable even over a game window. Default launch (no flag) must leave all
   pointer input unchanged.
5. Panel auto-pick and close/reopen from the PC (not minimize); OpenCode-only
   case if cheap.
6. Close captured game window → monitor fallback within ~2 s and flat mode.
7. SixDOFinator A-cycle: mono / SBS / AER / Force Monocular L/R / green-pixel
   fallback; watch AER readback stutter.
8. Menu: Apply gating, Reset/Save enablement, monocular-eye persistence, Close
   menu, Exit confirm.
9. 10–15 min soak: menu open/close, two VR toggles; watch memory, pps,
   `watchdog:` lines, and `present: desktop capture failed` (see §3).

## 1a. Resolved 2026-12-29 — `-analysisMode` agent tooling

- Behind `-analysisMode [1|0]` (default **off**, no temp folder/polling/writes):
  `%TEMP%\VD2XrAPI05_<pid>\` with queued/named frame requests
  (`frames`, `interval_ms`, `delay_ms`, `duration_ms`/`fps`, `name`,
  `source=main|panel|menu`, `timeout_ms`), atomic PNGs, atomic `manifest.json`,
  once-a-second atomic `status.json`, append-only `events.jsonl`, stale
  dead-PID folder cleanup, and automatic `stall_NN.png`+`.json` capture-stall
  evidence.
- Request parsing covered by `-selftest`; `test/test_analysis_mode.ps1` passes
  under `-no-xr` (default-off, JSON validity, 7278/7728 events, stale cleanup).
  Current 2026-12-31 release-prep exe `722C0198...`; committed baseline HEAD
  `61452be` (includes PNG Adler-32 fix, WGC frame-pool/main swapchain resize
  and level-state mouse forwarding, plus the release-prep WGC timeout fix).
- **Still [owner]/[unverified]:** live presented-session frame capture and
  manifest frame metadata, `source=panel`/`menu`, timeout while inactive, stall
  evidence. See checklist item 12 in `CURRENT_STATE.md`.

## 2. PARKED — haptics mapping

Relay maps 7278 value → milliseconds at amplitude 1 / 150 Hz (owner-verified
feel). Runtime source treats the value as amplitude with fixed pulse and
0.1/frame decay. **Do not change `ApplyHaptic` (`main.cpp:6820`) or README
wording without a hardware A/B** (send 0.5 / 1.0 / 30; compare relay vs device).
Full comparison in `WIRE_AND_PORTS.md` §5.

## 3. Resolved 2026-12-29 — `-no-pointer` scope (owner request)

- Original sub-agent diff made `UpdatePanelInteraction` and
  `UpdatePlanePointer` early-return globally, which blocked controller
  right-click on the captured Windows notification area/tray and the panel.
- Owner clarified: `-no-pointer` must stay **off by default** and only block
  controller input relayed into XrAPI game experiences (where 6DOF HMD/
  controller tracking is fed to the game). Relay UI/menu, editor panel, desktop
  capture, Windows tray/notification area and VR UI routing must never be
  blocked.
- Implemented `GamePointerBlocked()` + `UpdateSurface` per-surface
  `pointerMode`: only the Plane surface is blocked when an actual captured game
  window is active, or when the monitor was explicitly chosen as game
  projection (`-game-monitor` / `-game-window monitor`), **and the relay is in
  face-locked VR mode** (`d975d55` tightened the predicate to require
  `g_vrMode`; flat/2D panel mode keeps the controller pointer usable even over
  a game window). Desktop fallback after a game window closes is interactive
  again. Panel/menu/desktop paths and global SendInput/cursor paths are
  untouched.
- Verified tray callback + menu window still work via `-no-xr` + posted
  `WM_APP+1 / WM_RBUTTONUP`; menu opens with/without the flag. Build 0 warnings,
  `-selftest` PASS; exe+loader synced to `Release/` (2026-12-29 build hash
  `55D56EAE...`; current 2026-12-31 hash `722C0198...`).
- **WGC/CaptureService follow-up resolved:** the dead Tray right-click on the
  13:15 instance was not the menu code; the process was hung in WGC
  `CreateForMonitor` because Windows per-user `CaptureService_2917b794` was
  stuck `StopPending` (DCOM log: activation of
  `Windows.Graphics.Capture.Server.CapturableItem` timed out waiting for the
  service to stop). WGC then fails `0x80080005` after ~4 min and the blocked
  main thread cannot pump tray messages. `capture.cpp` now runs item creation
  on an MTA worker with an 8 s timeout and pumps thread messages while waiting
  (verified: menu opens by real right-click during the wait, startup fails
  cleanly in 8 s with the stuck-service hint). **Owner action:** reboot Windows
  (or force-restart the stuck `CaptureService_*`) to clear WGC; the relay
  cannot capture presentation until that service is healthy.

## 4. P4 — low-priority cleanup

- `DestroySessionResources()` does not destroy menu/cursor/grab-dot layer
  swapchains; they are recreated later. Harmless so far; tighten when session
  recreation is touched.
- Stale comment near `EndFramePresent` implies the mod decides presentation;
  the owner does (`g_vrMode`). `MODE_VR` is logged only.
- Tray tooltip says right-click switches the presented window; right-click
  actually opens the menu window. Update tooltip text.
- `-game-window monitor` / `-game-monitor` wording in usage is now acceptable
  (usage lists `'monitor'` as a special `-game-window` value); keep in step.
- Consider a `run.cmd` freshness guard: it launches whatever is in `bin/`
  even if sources are newer. Line-1 build stamp makes a cheap check possible.

## 5. Repository housekeeping

- Committed HEAD `61452be` tracks source, docs, scripts, project, assets,
  tests, and `external/openxr` (2026-12-05 public baseline). 2026-12-31 release
  prep fixes the WGC timeout worker use-after-free in `src/capture.cpp` and
  brings README/active docs in step with the last two commits (VR-only
  `-no-pointer`, head-fixed roll + mod-FOV mono immersive, level-state mouse
  forwarding, main swapchain resize). `Release/`, `bin/`, `obj/`, logs,
  layouts are ignored as intended. Commit boundaries remain an owner decision.
- Per owner rule, ready-to-deploy builds are synced to `Release/` (exe +
  `openxr_loader.dll`, hash-verified) and left gitignored. Do not force-add
  `Release/`.

## 6. Questions for the owner

| Question | Why |
|---|---|
| Is the face-locked-VR-only `-no-pointer` scope right (captured game window + explicit game-monitor blocked only in VR; flat/2D panel keeps pointer usable; desktop/panel/menu/tray/VR UI always allowed)? | Owner asked for this on 2026-12-29; d975d55 narrowed it to `g_vrMode` during AoE2 testing; flag stays opt-in/default off. Confirm on headset. |
| Should OpenCode outrank VS Code in the panel list? | List is VS Code-first (`main.cpp:2836`); one-line change in `kPanelCandidates`. |
| Are `-panel-distance 2.0 / -panel-width 4.8 / center` defaults still wanted? | Only apply when `-panel-*` passed; built-in rig is 1.6×0.9 at 2.2 m. |
| Is 0.4 first-class or compat-only? | Costs little, covered by `-selftest`; retire only on owner say-so. |
| Does the target mod present a usable image through the relay quad? | Decides play-path vs dev-only for low-spec-PC case. |
| Reboot to clear stuck `CaptureService_*` (or find why it gets stuck StopPending after VD streamer restarts)? | Found 2026-12-29: stuck per-user `CaptureService_2917b794` blocks WGC activation ~4 min → `0x80080005` and freezes the old tray pump. Code now times out in 8 s and pumps messages, but the service still needs OS restart; watch whether it recurs after VD streamer restarts. |

## 7. Do not do without a named reason

- No 0.6/0.7, binary packets, locate spaces, reference-space/controller
  declarations. Hard scope is deliberate.
- No per-eye projection/reprojection/lens correction/red-channel sync; sync
  pixel is read, never drawn.
- No Desktop Duplication (VD already captures); no modal menus/message boxes
  (they stall the frame loop); no cursor billboard (baked-in only).
- No depth effects built on layer order — submission order ≠ occlusion.
- Never delete `VD2XrAPI05.layout`.
