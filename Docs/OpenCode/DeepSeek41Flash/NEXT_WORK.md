# NEXT_WORK — decisions, fixes and the next headset session

The build is clean, the wire is correct, the product READMEs now match the
source, the panel reopen path is fixed, and haptics are parked. What remains is
the owner-only headset verification and low-priority cleanup.

## 1. Haptics — PARKED (owner-confirmed working)

The relay maps `L_HAPTICS`/`R_HAPTICS` to a millisecond duration at full
amplitude; the runtime source uses amplitude with a fixed pulse. The owner has
confirmed the relay feel works, so **do not change `ApplyHaptic()` or the README
mapping without an A/B on hardware**. The source-level comparison stays in
`WIRE_AND_PORTS.md` §5 for the next time it is touched.

If it is ever reopened, the experiment is: send `0.5`, `1.0` and `30` from a mod,
compare relay vs device, and only then decide whether to mimic the runtime's
per-frame amplitude pulses.

## 1b. AER/SBS — implemented, not yet hardware-tested

Implemented per the final decisions:

- `MODE_3D` selects content only; flat/immersive stays user-controlled.
- Flat shows the full SBS/living image; immersive SBS splits halves; immersive
  AER holds a double-wide living texture per eye.
- `(5,5)` sync pixel: blue = left, green = fallback to mono.
- Mono immersive sits at `screenDistance`, keeps mouse/lasers and the coding
  panel; AER/SBS immersive hide it.
- Force Monocular VR checkbox + left/right, applying to both AER and SBS,
  persisted in the layout.
- Game window close drops to flat.
- Build clean; `-selftest` PASS.

Needs a headset run with SixDOFinator's A-button cycle: mono, SBS, AER; then the
Force Monocular option (AER and SBS) and a green-pixel fallback. The AER GPU readback is the part to
watch for stutter on a weak PC.

## 2. Product docs — DONE

The root `README.md` and `Release/README.txt` were updated for:

- `-game-distance` 0.40, panel defaults 2.0 / 4.8 / center, built-in 1.6 × 0.9 m
  rig at 2.2 m;
- the missing `-game-scale`, `-capture-gamma`, `-capture-scale`, `-no-panel`,
  `-hand-flip-z`, `-panel-side center` flags and `Ctrl+Alt+V`;
- the hotkey fallback list and owner-verified haptics wording;
- the stale `src/xr/client.cpp` reference and the file tree / Release tracking.

`test/send_state.ps1`'s haptics comment was also corrected. Any further drift is
listed in `DOC_DRIFT.md`.

## 3. Panel selection/reopen — DONE

Startup and `TryReopenPanel()` now share `FindPanelWindow()`, with a priority
list: VS Code, Cursor, Devin Desktop, Windsurf, Trae, Kiro, Antigravity, Zed,
OpenCode, VSCodium, Ollama, then `Code`; explicit `-panel-title` overrides.
Only one panel is attached; it stays until its window closes, then the relay
re-searches every **5 seconds** while none is open. The search is one
`EnumWindows` pass for the whole list, not one pass per candidate, and it does
not run while a panel is attached — negligible next to the capture/compositor.

Gemini Code Assist runs inside VS Code/JetBrains (host title), Gemini's current
standalone IDE is Antigravity, and Meta's Muse Code is terminal-only; those do
not get browser-title matches. Rebuilt: 0 warnings, selftest PASS. The check is
a **desktop** action: close the editor window while the relay runs, then reopen
it. There is no XR close/reopen gesture, and if the editor stays up for the whole
session the path is simply not used.

## 4. P3 — owner verification on the headset

Use the checklist in `CURRENT_STATE.md` §7. The minimum session:

1. Build stamp, VDXR detected, expected ports, `state=FOCUSED`, ~90 pps.
2. Flat rig and VR chord; no double-roll when the head turns.
3. Clicks/drag/double-click on desktop, panel and menu; grip gating.
4. Panel auto-pick, close and reopen, including an OpenCode-only case.
5. Game window close → monitor fallback.
6. Menu Apply gating, Reset/Save, Close menu, Exit.
7. 10–15 minute soak with menu open/close and two VR toggles; watch memory,
   pps and `watchdog:`.

Do not call any of this "done" before the owner has run it; the PC build only
proves the wire and the compile.

## 5. P4 — low-priority code cleanup

- `DestroySessionResources()` does not destroy the menu, cursor or grab-dot
  layer swapchains. The AoE2 handover already noted it as harmless so far;
  tighten it when the session-recreation path is touched.
- Stale comment near `EndFramePresent` says the mod decides the presentation;
  the owner does (`g_vrMode`). `MODE_VR` is logged only.
- Tray tooltip says right-click switches the window; right-click opens the menu.
- `-game-window monitor` is accepted but only `-game-monitor` is in the usage
  text.
- Consider a build-stamp guard: `run.cmd` currently launches whatever is in
  `bin\`, even if a source file is newer. A one-line check (or a
  `build.ps1 -Check`) would prevent an agent from testing a stale exe. The
  `__DATE__ __TIME__` stamp is already on line 1.

## 6. P5 — repository housekeeping

The standalone repo is still effectively uncommitted:

- `git status` at the start of this session showed only the initial commit
  (`.gitignore`, `LICENSE`, a two-line README) and **everything else untracked**:
  `src/`, `test/`, the solution/project files, `build.ps1`, `fetch_openxr.ps1`,
  `run.cmd`, `app.rc`, `assets/`, `Release/`, `Docs/`, `bin/`, `obj/`,
  `external/`.
- `.gitignore` ignores `*.exe`, `*.dll`, `*.lib`, `*.obj`, `*.pdb`, `*.log`,
  and now `Release/`; it does not ignore `bin/`, `obj/` or `external/` as
  directories.
- `Release/` contains a deliberately shippable exe + `openxr_loader.dll` +
  `run.cmd` + `README.txt`. It is **intentionally not tracked**; the owner
  publishes releases manually on the website. `.gitignore` now ignores the
  whole folder, so do not "fix" that by force-adding it.

Decide the commit boundaries before sweeping `obj/` and `external/` in. A
sensible split:

1. Source, project files, scripts, assets, tests.
2. `Docs/` (shared `general_wxr` + this folder).
3. `.gitignore` additions for `bin/`, `obj/`, `external/`, and `*.layout` if the
   owner's rig should not be committed. Leave `Release/` ignored.

## 7. Questions for the owner

| Question | Why it matters |
|---|---|
| Is the default panel meant to be VS Code, OpenCode, or "whichever is running"? | Startup and reopen now share one list, but the order is still VS Code first. If OpenCode should win, change the candidate order in `FindPanelWindow()`. |
| Are the `-panel-distance 2.0` / `-panel-width 4.8` / `center` defaults still wanted, or are they legacy from the AoE2 tuning? | The built-in rig is 1.6 × 0.9 at 2.2 m; the flags describe a different, much larger panel. |
| Is 0.4 still needed as a first-class mode, or only as a compatibility flag? | It already costs little and is tested by `-selftest`; no change recommended unless the owner wants to retire it. |
| Does the target WXR mod present a usable image through the relay's quad, or does it need runtime stereo/sync? | Decides whether the lower-spec PC use case is a play path or development-only. Compare HWXR + relay frame time against the PCVR/SteamVR path on the same machine. |

## 8. Do not do without a named reason

- Do not add 0.6/0.7, binary packets, locate spaces, reference-space
  declarations or controller definitions. The hard scope is deliberate.
- Do not add per-eye projection, reprojection, lens correction or red-channel
  frame sync. AER/SBS split/hold only; the sync pixel is read, not drawn.
- Do not replace WGC with Desktop Duplication. VD is already capturing the
  desktop; a second duplication on the same output fails.
- Do not add a modal context menu or a modal message box. A modal loop stalls
  the frame loop and freezes the stream; the menu is a real window for that
  reason.
- Do not turn the cursor into a 3D billboard. It is baked into the captured
  image so it always marks the exact click pixel.
- Do not build depth-dependent effects on layer order. Layers composite in
  submission order, and nearer does not occlude farther.
- Do not delete `VD2XrAPI05.layout`. It is the owner's saved rig.
