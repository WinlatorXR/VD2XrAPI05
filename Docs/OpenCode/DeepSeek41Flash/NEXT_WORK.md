# NEXT_WORK — owner headset pass, parked items, cleanup

Updated 2026-12-29. `Docs/OpenCode/DeepSeek41Flash/` and `Docs/general_wxr/`
are active; `Docs/OpenCode/TinselAlpha/` is archival only.

## 1. Owner-only headset verification (the real gate) [owner]

Use the checklist in `CURRENT_STATE.md` §7. Minimum session:

1. Build stamp, VDXR detected, expected ports, `state=FOCUSED`, ~90 pps.
2. Flat rig and VR chord; no double-roll on head turn; immersive game plane
   display-only, coding panel still grabbable.
3. Markers red-left/blue-right; trigger/A/B/X/Y/stick reach desktop, panel and
   menu; click vs drag vs double-click feel; grip gating.
4. **Tray right-click / window-picker regression:** without `-no-pointer`,
   controller right-click on the captured Windows notification area's relay
   tray icon opens the relay menu window with `Show one window` list. (Or use
   `Ctrl+Alt+M/N`, the in-headset L+R trigger + both stick-click chord, or the
   physical mouse.) Confirm `-no-pointer` logs `controller pointer: DISABLED`
   and suppresses only controller PC pointer/click/wheel.
5. Panel auto-pick and close/reopen from the PC (not minimize); OpenCode-only
   case if cheap.
6. Close captured game window → monitor fallback within ~2 s and flat mode.
7. SixDOFinator A-cycle: mono / SBS / AER / Force Monocular L/R / green-pixel
   fallback; watch AER readback stutter.
8. Menu: Apply gating, Reset/Save enablement, monocular-eye persistence, Close
   menu, Exit confirm.
9. 10–15 min soak: menu open/close, two VR toggles; watch memory, pps,
   `watchdog:` lines, and `present: desktop capture failed` (see §3).

## 2. PARKED — haptics mapping

Relay maps 7278 value → milliseconds at amplitude 1 / 150 Hz (owner-verified
feel). Runtime source treats the value as amplitude with fixed pulse and
0.1/frame decay. **Do not change `ApplyHaptic` (`main.cpp:5872`) or README
wording without a hardware A/B** (send 0.5 / 1.0 / 30; compare relay vs device).
Full comparison in `WIRE_AND_PORTS.md` §5.

## 3. Diagnosed 2026-12-29 — tray right-click / `-no-pointer`

- Another sub-agent added `Config::noPointer` (`-no-pointer`), returning early
  from `UpdatePanelInteraction`/`UpdatePlanePointer`. That suppresses the
  controller pointer path that moves/clicks the PC mouse on the captured
  desktop/panel — including right-click (A/X) on the Windows notification area
  (e.g. the relay tray icon) used to open the relay menu/window selector.
- Verified tray callback + menu window itself still work with and without
  `-no-pointer` (`-no-xr` + posted `WM_APP+1 / WM_RBUTTONUP`); the menu opens.
  Physical mouse works. Only controller pointer/click is suppressed by design.
- Flag completed and documented in `main.cpp` (usage/config log), root README,
  `general_wxr/VD2XRAPI05.md`, and these notes; remaining PC-cursor paths
  guarded; `-help` dangling `-game-scale` fragment removed. Build 0 warnings,
  selftest PASS; exe+loader synced to `Release/` (hash verified).
- Separate observation: `Release/VD2XrAPI05.log` from 12:52–12:57 shows a
  launch with `-forward-input`, markers off, hotkeys off, game-window title
  miss → desktop, then `present: desktop capture failed: CreateForMonitor
  (HRESULT 0x80080005)` + `startup failed` ~4 min in. That kills the process
  (tray disappears). Cause not investigated yet; treat WGC failure/restart
  separately from the pointer diagnosis. Watch whether it reproduces.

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

- HEAD `a61b229` tracks source, docs, scripts, project, assets, tests, and
  `external/openxr` (from the 2026-12-05 public commit). Working tree currently
  has `src/main.cpp` modifications (`-no-pointer` + help fix) and untracked
  `VD2XrAPI05.code-workspace`; `Release/`, `bin/`, `obj/`, logs, layouts are
  ignored as intended. Commit boundaries remain an owner decision.
- Per owner rule, ready-to-deploy builds are synced to `Release/` (exe +
  `openxr_loader.dll`, hash-verified) and left gitignored. Do not force-add
  `Release/`.

## 6. Questions for the owner

| Question | Why |
|---|---|
| Should `-no-pointer` stay as an opt-in presentation-only flag, or be removed? | It was added by another sub-agent without docs/logging. Now documented and gated; default off. Keeping it is harmless, but it caused the right-click symptom when active. |
| Should OpenCode outrank VS Code in the panel list? | List is VS Code-first (`main.cpp:2836`); one-line change in `kPanelCandidates`. |
| Are `-panel-distance 2.0 / -panel-width 4.8 / center` defaults still wanted? | Only apply when `-panel-*` passed; built-in rig is 1.6×0.9 at 2.2 m. |
| Is 0.4 first-class or compat-only? | Costs little, covered by `-selftest`; retire only on owner say-so. |
| Does the target mod present a usable image through the relay quad? | Decides play-path vs dev-only for low-spec-PC case. |
| What caused `CreateForMonitor (0x80080005)` in the 12:52 run? | If repeatable, WGC capture dies after ~4 min and exits; needs separate investigation (VD/WGC state, another capture process, display mode change, or WGC service failure). |

## 7. Do not do without a named reason

- No 0.6/0.7, binary packets, locate spaces, reference-space/controller
  declarations. Hard scope is deliberate.
- No per-eye projection/reprojection/lens correction/red-channel sync; sync
  pixel is read, never drawn.
- No Desktop Duplication (VD already captures); no modal menus/message boxes
  (they stall the frame loop); no cursor billboard (baked-in only).
- No depth effects built on layer order — submission order ≠ occlusion.
- Never delete `VD2XrAPI05.layout`.
