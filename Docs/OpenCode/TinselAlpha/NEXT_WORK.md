# NEXT_WORK — owner headset pass first, then cleanup

## 1. P3 — headset verification (the real gate) [owner]

Nothing below counts as done until the owner runs it in the headset. Minimum
session (from `CURRENT_STATE.md` checklist):

1. Build stamp line 1 matches newest source; `VirtualDesktopXR`, `VDXR
   detected: yes`, expected ports; `state=FOCUSED`, steady pps, `hmd=` moves.
2. Flat two-panel rig; VR chord (L+R grip + both stick clicks) face-locks and
   toggles back; no double-roll on head turn.
3. Markers red-left/blue-right; trigger/A/B/X/Y/stick reach desktop, panel
   and menu; grip gating; click vs drag feel.
4. Panel auto-pick + close/reopen (desktop action — close the editor window
   on the PC; minimising is not a reliable WGC test). Include an
   OpenCode-only case if cheap.
5. Close captured game window → monitor fallback ≤ ~2 s, drops to flat.
6. SixDOFinator A-cycle: mono / SBS / AER / Force Monocular L+R / green-pixel
   mono fallback. Watch AER GPU readback for stutter on a weak PC.
7. Menu: Apply gating, Reset/Save enablement, monocular-eye persistence,
   Close menu, Exit confirm.
8. 10–15 min soak: menu open/close, two VR toggles; watch memory, pps,
   `watchdog:` lines, idle-headset `xrWaitFrame` hold recovery.

## 2. PARKED — haptics mapping

Relay: value → ms duration at amplitude 1 (owner-verified feel).
Runtime source: value → amplitude, fixed pulse, 0.1/frame decay.
**Do not change `ApplyHaptic` (`main.cpp:5856`) or its README wording
without a hardware A/B** (send 0.5 / 1.0 / 30; compare relay vs device).
Full comparison in `WIRE_AND_PORTS.md`. Tracking unaffected either way.

## 3. AER/SBS — implemented, hardware-unproven [owner]

Implemented per final owner decisions (content-only `MODE_3D`, SBS halves,
AER living double-wide, `(5,5)` read, mono immersive ~2 m, Force Monocular,
flat-on-window-loss). Build + self-test pass; headset behaviour is §1.6.

## 4. P4 — low-priority cleanup (carried from archival notes, still open)

- `DestroySessionResources()` does not destroy menu/cursor/grab-dot
  swapchains (recreated later instead). Harmless so far; tighten when the
  session-recreation path is next touched.
- Stale comment near `EndFramePresent` implies the mod decides presentation;
  owner does (`g_vrMode`).
- Tray tooltip says right-click switches window; it opens the menu.
- `-game-window monitor` accepted but only `-game-monitor` is in usage text.
- `-help` text glitch found 2026-12-05: the `-game-scale` entry ends with a
  dangling fragment (`…0.019 m / 0.75 in is inside the near plane and
  clips).`) that belongs to the `-game-distance` entry. Cosmetic; fix with
  the next `main.cpp` touch. **[verified by running -help]**
- Consider a `run.cmd` freshness guard: it launches whatever is in `bin\`
  even if sources are newer. The line-1 build stamp already allows a cheap
  check (`general_wxr/CLAUDE.md` recommends refusing stale binaries).

## 5. P5 — repository housekeeping [verified 2026-12-05]

Still effectively uncommitted (HEAD = `1e23853` initial only). Suggested
boundaries — **owner decision, not yet taken**:

1. Source, project files, scripts, assets, tests.
2. `Docs/` (`general_wxr` + `DeepSeek41Flash` archival + this folder).
3. Ignore rules: `external/` currently shows as untracked (downloaded SDK,
   regenerable via `fetch_openxr.ps1`) — add it (and consider `bin/`, `obj/`
   dir rules, `*.layout`) before any `git add -A`. Keep `Release/` ignored.

## 6. Questions for the owner

| Question | Why |
|---|---|
| Is committed history wanted now, and with what boundaries (§5)? | Everything sits untracked; an accidental `git add -A` sweeps in the SDK. |
| Should OpenCode outrank VS Code in the panel list? | List is VS Code-first (`main.cpp:2839`); one-line change in `kPanelCandidates`. |
| Are `-panel-distance 2.0 / -panel-width 4.8 / center` still wanted? | They only apply when a `-panel-*` flag is passed; built-in rig is 1.6×0.9 @ 2.2 m. Legacy AoE2 tuning? |
| Is 0.4 still first-class or compat-only? | Costs little, covered by `-selftest`; retire only on owner say-so. |
| Does the target mod present a usable image via the relay quad? | Decides play-path vs dev-only for the low-spec-PC use case; compare relay vs PCVR frame time on same machine. |

## 7. Do-not-do list (unchanged from archival set)

- No 0.6/0.7, binary packets, locate spaces, reference-space/controller
  declarations. Hard scope is deliberate.
- No per-eye projection/reprojection/lens correction/red sync; the sync
  pixel is read, never drawn.
- No Desktop Duplication (VD already captures); no modal menus/message
  boxes (they stall the frame loop); no cursor billboard (baked-in only).
- No depth effects built on layer order — submission order ≠ occlusion.
- Never delete `VD2XrAPI05.layout`.
