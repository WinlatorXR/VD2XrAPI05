# OpenCode / DeepSeek V4.1 Flash — live notes for VD2XrAPI05

**Updated 2026-12-31.** This folder and `Docs/general_wxr/` are the **active**
documentation sets. `Docs/OpenCode/TinselAlpha/` was written on 2026-12-05 and
is **archival only** — do not edit it and do not treat it as current where it
disagrees with `src/` or this folder. The root `README.md` is the user manual;
the source is the truth and `DOC_DRIFT.md` records any difference.

## What changed since the 2026-12-02 notes

The 2026-12-05 TinselAlpha work was previously documented only in the now
archival folder. It is folded into this active set:

- `-no-picker` is the **default** (bare launch = whole desktop, no prompt);
  `-picker` opts back into the numbered console picker.
- `-no-display` / `-tracking-only` / `-headless` are explicit data-only modes.
  Their tray icon stays and right-click opens a small modal Close-or-dismiss
  popup (no presentation stream to freeze).
- In immersive (VR) mode the game/desktop plane is display-only: grips cannot
  grab, push, scale or turn it; the coding panel can still be grabbed. Flat
  mode is unchanged.
- `Release/` is the ready-to-deploy folder (exe + loader dll + launcher/manual;
  hash-checked against `bin/`). It stays gitignored; the owner publishes it.

## What this 2026-12-29 session did

1. Read the active source and docs, including the 2026-12-05 archival notes,
   and folded those still-current behaviours into this folder.
2. **Diagnosed the "can't right-click the notification bar / tray to open the
   window-select popup" regression.** The only uncommitted source change was a
   five-line `-no-pointer` addition from another sub-agent:
   - `UpdatePanelInteraction()` and `UpdatePlanePointer()` return immediately
     when `g_cfg.noPointer` is true.
   - Those two functions are what turn controller rays into PC mouse movement,
     clicks (right-click = A/X) and scroll on the captured panel/desktop.
   - Therefore, in flat mode, that earlier global version blocked controller
     right-click on the captured Windows notification area/tray (and panel).
     The relay tray icon's own click callback and the menu window were fine:
     tested with `-no-xr` by sending `WM_APP+1 / WM_RBUTTONUP` to the tray HWND
     with and without `-no-pointer`; the menu window is created and visible.
     The final scoping above removes that side effect: only game projections
     are blocked, desktop/tray/panel/menu remain interactive.
   - The physical PC mouse still opens the tray menu; the relay menu also opens
     from the tray icon, `Ctrl+Alt+M/N`, or the L+R trigger + both stick-click
     chord. The Release log from 12:52:59 shows the launch used non-default
     flags (`-forward-input`, markers off, hotkeys off, game-window title); if
     `-no-pointer` was on the command line that explains the dead controller
     right-click. It is now printed in the config log so this is unambiguous.
   - **Root cause of the dead tray icon found (2026-12-29 follow-up):** the
     running instance's console showed startup blocked after `present: blit
     pipeline ready` inside `SetupPresentation` / WGC `CreateForMonitor`. System
     DCOM events logged `activation of CLSID
     Windows.Graphics.Capture.Server.CapturableItem timed out waiting for the
     service CaptureService_2917b794 to stop`. `Get-Service
     CaptureService_2917b794` was **StopPending** (svchost PID 7540). That
     blocks WGC item activation for ~4 minutes in DCOM, then returns
     `0x80080005`, while the main thread cannot pump the tray window's messages
     — so both physical-mouse and VD right-clicks on the relay icon do nothing
     (Steam's icon works because its app pumps its own messages). Verified
     physically: a clean `-no-xr` instance opens its menu on real right-click;
     the stuck instance does not.
     **Fix:** added an MTA worker + 8 s timeout + thread message pump around
     WGC item creation in `src/capture.cpp` (`CreateItemWithTimeout`), so the
     relay menu works during startup, a stuck CaptureService fails in 8 s with
     a clear message, and subsequent attempts fail fast. **Environment still
     needs clearing by the owner:** reboot Windows (or force-restart the stuck
     `CaptureService_*`) before presentation capture will succeed.
3. Scoped `-no-pointer` per owner instruction (2026-12-29): it is **off by
   default** and only blocks controller mouse/click/scroll relayed into an
   XrAPI game projection **while in face-locked VR mode** (`d975d55` added the
   `g_vrMode` condition during AoE2 testing; flat/2D panel mode keeps the
   controller pointer usable even over a game window). `GamePointerBlocked()`
   returns true only when `noPointer && g_gameMode && g_vrMode` and either a
   non-monitor game window is captured or the monitor was explicitly selected
   as the game projection (`-game-monitor` / `-game-window monitor`).
   `UpdateSurface` turns off only `pointerMode` for that plane; panel, menu,
   desktop capture, Windows tray/notification UI and all VR UI routing stay
   live. Log line is `controller pointer: game-only (-no-pointer; ...)`.
   Documented in `PrintUsage`, root `README.md`, `general_wxr/VD2XRAPI05.md`
   and this active folder.
4. Removed the dangling `-game-scale` help line left from the earlier edit.
5. Rebuilt `Release|x64`: **0 warnings, 0 errors**; `-selftest`: **PASS**.
   Copied `VD2XrAPI05.exe` and `openxr_loader.dll` to `Release/`; SHA-256 of
   the rebuilt exe matches `bin/`.
6. 2026-12-31 release prep: fixed the WGC timeout worker use-after-free in
   `src/capture.cpp` (`CreateItemWithTimeout` now uses shared heap state and
   copied callback/strings); synced docs for VR-only `-no-pointer`, head-fixed
   roll/mod-FOV mono immersive, stateful mouse forwarding and WGC/main
   swapchain resize; refreshed `Release/README.txt` and release package; final
   build hash recorded in `CURRENT_STATE.md`.

## Files here

| File | What it is |
|---|---|
| **[CURRENT_STATE.md](CURRENT_STATE.md)** | Current identity, build/verify status, defaults, features, owner-only checks |
| **[CODE_MAP.md](CODE_MAP.md)** | Files and current `main.cpp` anchors (2026-12-31 line numbers) |
| **[WIRE_AND_PORTS.md](WIRE_AND_PORTS.md)** | This relay's exact emit/consume contract and ports |
| **[DOC_DRIFT.md](DOC_DRIFT.md)** | Manual vs source drift, active-folder policy, open low-priority items |
| **[NEXT_WORK.md](NEXT_WORK.md)** | Owner headset checklist, parked items, cleanup, open questions |

## Provenance tags

| Tag | Means |
|---|---|
| **[verified]** | read from `src/` or produced by a command run on 2026-12-29/31 |
| **[build]** | confirmed by the 2026-12-31 Release build or `-selftest` |
| **[spec]** | from `Docs/general_wxr/` or the XrApi documentation |
| **[runtime]** | from the WinlatorXR Java/native source, branch named |
| **[owner]** | requires the headset and the owner's judgement |
| **[unverified]** | an assumption; do not build on it |

## Standing rules

- **Hard scope is XrApi 0.4 and 0.5.** No 0.6/0.7, no binary packets, no
  dynamic locate spaces, no drawn sync pixel. AER/SBS presentation is flat
  per-eye quads of captured windows only; the relay is not a runtime.
- **The sync pixel belongs to the mod, not the relay.** The relay reads `(5,5)`
  blue/green for AER/SBS eye/format selection only.
- **Never ship the relay in place of a device test.** One change per restart or
  deploy; diagnostics behind `-verbose` only.
- **`VD2XrAPI05.layout` next to the exe is the owner's rig.** Do not delete it.
- **Build stamp first.** Line 1 logs `__DATE__ __TIME__`; check it before
  believing any result.
- **Ready-to-deploy builds go in `Release/`** (exe + `openxr_loader.dll`,
  hash-verified against `bin/`, keep `run.cmd`/`README.txt` in sync). The folder
  stays gitignored. A stale Release exe is how a fixed bug keeps looking broken.
- **PC-input rule** (`general_wxr/PC_INPUT.md`): an XrAPI mod must not synthesise
  Windows input to drive its game; the relay's `-forward-input` is an explicit
  PC-side debug path and not a mod pattern.
- **Do not relitigate shared choices** in `general_wxr/CLAUDE.md` unless asked.
