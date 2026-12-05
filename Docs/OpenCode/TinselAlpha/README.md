# OpenCode / Tinsel Alpha — live notes for VD2XrAPI05

**Started 2026-12-05.** This folder is the live agent documentation set for
this standalone repository from now on.

- `Docs/OpenCode/DeepSeek41Flash/` is **archival only** (owner instruction,
  2026-12-05). It was accurate when written on 2026-12-02 and is worth reading
  as history, but it will not be kept up to date — do not edit it, and do not
  treat it as current truth where it disagrees with `src/` or with this folder.
- `Docs/general_wxr/` is the shared WinlatorXR/XrApi guidance that travels
  between ports. It is not tool-specific and is not superseded by anything here.
- The root `README.md` is the user manual. Where any prose disagrees with
  `src/`, the source wins and `DOC_DRIFT.md` here records it.

## What I read before writing this (2026-12-05, in this order)

1. `Docs/OpenCode/DeepSeek41Flash/` — all six files (archival handover).
2. `Docs/general_wxr/` — all of it, in its own `README.md` order, plus
   `CLAUDE.md` (standing instructions), `PC_INPUT.md`, and
   `SixDOFinatorCalibration/SamplePoseData.txt`.
3. Root `README.md` in full.
4. Spot-checked `src/` directly: `Config` defaults (`main.cpp:144`),
   `kPanelCandidates`/`FindPanelWindow` (`main.cpp:2838/2856`), built-in rig
   constants (`main.cpp:931-938`), and function anchors for `CODE_MAP.md`.
5. Rebuilt from scratch and ran the self-test myself (see `CURRENT_STATE.md`).

Deliberately **not** done: `Docs/general_wxr/PROJECT_PLAN.md` was read but not
copied out and filled in. That template is per-game port intake; this repo is
the relay tool itself, there is no target game, licence question or mod
vector to intake. If a specific game mod becomes the work, copy it then.

## One-paragraph verdict

The relay is real and healthy: clean rebuild on 2026-12-05, encoder self-test
PASS (0.4 = 32 tokens, 0.5 = 41 tokens, order/precision/input parsing all
green). The wire, the ports and the defaults in the root manual match the
source. What remains unverified is everything that needs the headset —
presentation, chords, click routing, AER/SBS split/hold, the menu in-headset,
and a soak — exactly as the archival notes said. Haptics stay **parked**:
the relay maps the 7278 value to milliseconds at full amplitude, the runtime
source treats it as amplitude/level, and the owner confirms the relay feel
works. Do not "fix" that without a hardware A/B.

## Files here

| File | What it is |
|---|---|
| **[CURRENT_STATE.md](CURRENT_STATE.md)** | Verified state on 2026-12-05: build/self-test results, git state, what is still owner-only |
| **[CODE_MAP.md](CODE_MAP.md)** | Files and current `main.cpp` anchors (2026-12-05 line numbers) |
| **[WIRE_AND_PORTS.md](WIRE_AND_PORTS.md)** | This relay's exact emit/consume contract, kept short; shared protocol stays in `general_wxr` |
| **[NEXT_WORK.md](NEXT_WORK.md)** | Owner headset checklist, parked items, low-priority cleanup, open questions |
| **[DOC_DRIFT.md](DOC_DRIFT.md)** | Drift found on 2026-12-05 (mostly archival-note staleness; root manual checked clean) |

## Provenance tags (same scheme as the archival set)

| Tag | Means |
|---|---|
| **[verified]** | read directly out of `src/` or produced by a command run on 2026-12-05 |
| **[build]** | confirmed by the 2026-12-05 rebuild or `-selftest` |
| **[spec]** | from `Docs/general_wxr/` or the XrApi documentation |
| **[runtime]** | from the WinlatorXR Java/native source, branch named |
| **[owner]** | requires the headset and the owner's judgement |
| **[unverified]** | assumption or stale claim; do not build on it |

## Standing rules (inherited, unchanged)

- **Hard scope: XrApi 0.4/0.5 only.** No 0.6/0.7, no binary packets, no
  dynamic locate spaces, no drawn sync pixel. The relay never renders the
  game's frames; optional presentation only re-presents captured windows.
- **The sync pixel belongs to the mod, not the relay.** The relay reads
  `(5,5)` blue/green for AER/SBS eye/format selection only. **[spec]**
- **Never ship the relay in place of a device test.** One change per
  restart/deploy; diagnostics behind `-verbose` only.
- **Ready-to-deploy builds always go in `Release/`** (owner rule,
  2026-12-05): every build meant to run gets copied there — exe +
  `openxr_loader.dll`, with `run.cmd`/`README.txt` kept in sync — hash-
  verified against `bin\`. A stale `Release\` exe is how a fixed bug
  keeps "not working" (the Dec 2 exe sat there while `bin\` moved on).
  The folder stays gitignored; deploying files is not committing them.
- **`VD2XrAPI05.layout` next to the exe is the owner's rig.** Do not delete
  it to "clean up".
- **Build stamp first.** Line 1 logs `__DATE__ __TIME__`; check it before
  believing any result. **[verified]**
- **Do not relitigate the shared choices** in `general_wxr/CLAUDE.md`
  (0.4/0.5 target, direct modding, keep the game's renderer, measure on
  device) unless the owner asks.
- **PC-input rule that applies to mods tested through this relay**
  (`general_wxr/PC_INPUT.md`): in an XrAPI mod, do not synthesise Windows
  input (`SendInput`, `PostMessage(WM_KEY*)`, cursor warps) to drive the
  game — call the game's own consumer or write the state it reads. Note the
  relay's own `-forward-input` is a deliberate, opt-in PC-side debug path
  and is not a mod pattern to copy into a shipped mod. **[spec]**
