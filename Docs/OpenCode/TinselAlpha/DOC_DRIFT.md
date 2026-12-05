# DOC_DRIFT — checked 2026-12-05

Source wins. Severity: **HIGH** changes behaviour/misleads a tester,
**MED** real inaccuracy, **LOW** cosmetic/stale path.

## Root `README.md` — checked, clean

Read in full and spot-checked against `src/` on 2026-12-05: flag defaults
vs `Config` (`main.cpp:144-203`), built-in rig vs constants (`:931-938`),
panel priority list vs `kPanelCandidates` (`:2838`), wire/token tables vs
`-selftest` output. **No drift found.** Two tree-listing lines are now
stale by folder policy only (see LOW row below, fixed with this session's
notes).

## This session's findings

| # | Where | Claim | Source truth | Sev / status |
|---|---|---|---|---|
| 1 | `DeepSeek41Flash/CURRENT_STATE.md` §5 defaults table | `-panel` auto candidates = "VS Code, OpenCode, Code" | `kPanelCandidates` (`main.cpp:2838-2851`): VS Code, Cursor, Devin Desktop, Windsurf, Trae, Kiro, Antigravity, Zed, OpenCode, VSCodium, Ollama, Code. The archival §4.3/§4.6 text has the long list right; only the §5 table row is stale. | **MED** — archival, will not be fixed there; recorded here + `CURRENT_STATE.md` |
| 2 | `DeepSeek41Flash/CODE_MAP.md` | `main.cpp` ~8,000 lines; section ranges to ~8,115 | 8,929 lines on 2026-12-05; anchors moved (e.g. `MainLoop` 6547, `ParseArgs` 6998, `RunSelfTest` 7301). `FindPanelWindow` is at 2856, not ~2856-by-luck only. | **LOW** — superseded by `TinselAlpha/CODE_MAP.md` |
| 3 | `-help` output (`PrintUsage`) | `-game-scale` entry ends `…>1 overscans… 0.019 m / 0.75 in is inside the near plane and clips).` | Dangling fragment of the `-game-distance` sentence glued onto `-game-scale`. Behaviour unaffected. | **LOW** — open, listed in `NEXT_WORK.md` §4 |
| 4 | Root `README.md` §14 file tree | `Docs/OpenCode/DeepSeek41Flash/  live agent notes` | Folder is archival-only as of 2026-12-05; live notes are `Docs/OpenCode/TinselAlpha/`. | **LOW** — fixed in this session |

## Carried over from the archival set (still true, still open)

- **Haptics wording** — PARKED, not drift: relay README correctly says
  owner-verified milliseconds; runtime source says amplitude. Do not
  "correct" either without hardware A/B. See `WIRE_AND_PORTS.md`.
- `general_wxr/VD2XRAPI05.md` / `TOOLS.md` say `tools/VD2XrAPI05` — correct
  for vendored copies in game repos; this standalone repo is the exception.
  Leave the shared files alone.
- `DestroySessionResources()` swapchain cleanup gap, stale `MODE_VR`
  comment, tray tooltip wording, absent `-game-window monitor` in usage —
  all LOW code/comment items, tracked in `NEXT_WORK.md` §4.

## Confirmed 2026-12-05 — DeepSeek's final Force Monocular VR change

Owner asked to confirm docs match DeepSeek's last change. Checked against
source, both manuals, and a live `-no-xr` run (temp copy; owner's
`VD2XrAPI05.layout` untouched):

- Menu label is literally "Force Monocular VR" with "Left eye"/"Right eye"
  radios (`main.cpp:8365-8380`), staged until Apply like all menu controls.
- Applies to **both** immersive SBS and AER: SBS keeps chosen half
  (`XR_EYE_VISIBILITY_BOTH`, full rate, `:4772-4775`); AER shows chosen eye
  to both (`:4789-4792`) and ignores the other eye's frames via the
  `g_vrMode && forceMonocular` gate in `UpdateStereoFromCapture`
  (`:2796-2799`), which is what halves its rate. Flat mode unaffected —
  the gate requires `g_vrMode`, and flat composition (`:4801-4804`) always
  draws the full image.
- No `aerSingleEye` remains anywhere in `src/`; names are
  `forceMonocular` / `monocularEyeIndex` (0=left, 1=right, default right).
- Persisted: `prefs` line now writes 5 fields (`:3149-3151`) incl. eye;
  applied at startup and logged (`:8847-8850`); reset returns off/right
  (`:3376-3377`).
- Backward compatible: loader accepts `got >= 3` and only applies the
  monocular fields at `got >= 5` (`:3207-3217`). Reproduced live: the
  owner's current on-disk layout has the old 3-field
  `prefs 1.000 0.400 1`, and `-no-xr` startup logged
  `layout: prefs scale 1.00, distance 0.40 m, grab frame on, monocular
  off/right`. (Theoretical edge: a hypothetical intermediate 4-field file
  would lose its on/off bit to the defaults — no such file exists here.)
- Docs match in all four places: root `README.md` (:336-337, :388-391),
  `Release/README.txt` (:85, :99-100), `DeepSeek41Flash/*` (archival), and
  this folder (`CURRENT_STATE.md`, `WIRE_AND_PORTS.md`, `CODE_MAP.md`).
- Still **no headset test** — behaviour above is source-verified only;
  SixDOFinator SBS→AER cycle remains the owner check (`NEXT_WORK.md` §1.6).

## SixDOFinator button finding — 2026-12-05, owner chose leave-as-is

Symptom: left grip couldn't pick objects up; left fist squeeze fired the
*right* gun. Not a wire bug. Verified end-to-end:

- Relay: `packet.buttons[BTN_L_GRIP] = frame.left.squeezeClick` etc.
  (`main.cpp:5668-5698`), hand actions bound to `/user/hand/left|right`
  (`:1146`), log showed `L_GRIP`/`R_GRIP` firing. Wire indices match the
  runtime order in `xrapi.h`.
- SixDOFinator (`SixDOFinator_SampleProject`): `ReadPosData` parses the
  same indices correctly, but `btn*` are private and used only for
  `debugLogButtonInputs`. Gameplay (`PlayerHandScript`, `LaserPistol`)
  reads **Unity Input**: left hand = Enter (fire) / Space (grip) / X / Y;
  right hand = mouse-left (fire) / mouse-right (grip) / A / B.
- On PC the relay sends no such keys, except laser clicks (trigger =
  left click → Unity mouse-left → *right* pistol). On device WinlatorXR
  does this translation at container level; the relay deliberately does
  not (per `general_wxr/PC_INPUT.md`, synth input belongs to debug shims,
  not the wire).
- Owner decision 2026-12-05: **leave as-is**. No compat shim, no sample
  patch. Verify bools via relay log `last=` / SixDOFinator debug log;
  drive sample gameplay with PC keyboard/mouse if needed.

Bug-1 recap for the record: stereo/mode failures that day were duplicate
SixDOFinator instances flip-flopping `MODE_3D` (1↔0 per packet in log)
plus desktop (non-window) capture, where stereo deliberately never
engages (`UpdateStereoFromCapture` gate). Single instance +
`-game-window SixDOFinator` engaged SBS/AER and Force Monocular — owner
confirmed working.

## Claims that look wrong but are correct [verified]

- `-haptics` on by default; `-forward-input` off; `-space LOCAL` default.
- Built-in panel and plane identical size/distance (differ only in Y) — intended.
- `-panel-distance/-width` inert unless a `-panel-*` placement flag is passed.
- `MODE_VR = 0` does not stop this relay (real runtime would) — deliberate.
- FOV degrees, integer `HMD_SYNC`, suffix-before-flags, mixed precision —
  all runtime-faithful, all covered by `-selftest`.
