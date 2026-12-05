# OpenCode / DeepSeek V4.1 Flash — notes for VD2XrAPI05

**Written 2026-12-02.** This is the live documentation set for the standalone
relay from this point on. The root `README.md` is the user manual; the
`Docs/general_wxr/` set is the shared WinlatorXR/XrAPI guidance that travels
between ports and tools. Where any of them disagree with `src/`, the source is
the truth and `DOC_DRIFT.md` records the difference.

## What this session did

1. Read the root `README.md`, then every file in `Docs/general_wxr/` in the
   order its own `README.md` gives.
2. Read the complete source: `src/main.cpp` (~8,000 lines), `xrapi`, `udp`,
   `input_forward`, `capture`, and the three PowerShell test scripts.
3. Built x64 Release from the standalone tree with `build.ps1`:
   **0 warnings, 0 errors**, exe at `bin\x64\Release\VD2XrAPI05.exe`.
4. Ran `-selftest`: **PASS**, 0.4 = 32 tokens, 0.5 = 41 tokens, order and
   precision checks green.
5. Checked the relay's defaults against the source rather than the manual, and
   checked the haptics claim against the WinlatorXR source (`XrHaptics.java`,
   `xr/input.c`, both `main` and `cmod_bionic`). The owner reports the current
   relay haptics feel is working, so the mapping is parked, not changed.
6. Found and documented the drift, and folded the general protocol correction
   back into `Docs/general_wxr/` (the runtime value is an amplitude/level, not
   a duration). The relay's own millisecond mapping stays as the verified
   behaviour.
7. Fixed panel selection: startup and reopen now share one priority list
   (VS Code, Cursor, Devin Desktop/Windsurf, Trae, Kiro, Antigravity, Zed,
   OpenCode, VSCodium, Ollama, Code), show only the first match, and re-search
   every 5 s when none is open. The lookup is one `EnumWindows` pass. Rebuilt:
   0 warnings, selftest PASS.
8. Updated the root `README.md` and `Release/README.txt` to the source defaults,
   missing flags and the new panel selection behaviour.
9. Implemented AER/SBS presentation from the final owner decisions: `MODE_3D`
   content-only switching, SBS half-quads, AER living double-wide texture with
   per-eye hold, `(5,5)` blue/green sync pixel, mono immersive at ~2 m with
   mouse/lasers, Force Monocular VR (AER and SBS) menu option, and
   flat-on-game-window-loss.

Nothing in the presentation path was verified on a headset in this session. The
build and the encoder were verified on the PC; the presentation, chords and
clicks still need the owner. Haptics are owner-confirmed working.

## The one-paragraph verdict

This is a real, working relay, not a sketch: the wire encoder is small and
correct, the self-test is meaningful, the build is clean at `/W4`, and the
presentation layer is a substantial piece of desktop software in its own right.
The tool was **ahead of its own manual** — the built-in flat/panel rig, panel
placement defaults, missing flags and haptics wording in the root README all
described an earlier tuning session. Both READMEs now match the source. The one
behavioural question was **what a positive `L_HAPTICS`/`R_HAPTICS` value means**:
the runtime source treats it as vibration amplitude, while the relay maps it to
a millisecond duration. The owner reports the current feel works, so the relay
mapping is parked; the `general_wxr` note remains for the next time it is
touched. Tracking is unaffected.

## Read in this order

| File | What it is |
|---|---|
| **[CURRENT_STATE.md](CURRENT_STATE.md)** | What the tool does now, verified defaults, build/run/verify, and what is still owner-only |
| **[CODE_MAP.md](CODE_MAP.md)** | The files and the section map of the monolithic `main.cpp`; where to change what |
| **[WIRE_AND_PORTS.md](WIRE_AND_PORTS.md)** | The exact 0.4/0.5 wire, ports, 7278/7728 semantics, and the haptics finding |
| **[DOC_DRIFT.md](DOC_DRIFT.md)** | Manual vs source, with line references and severity. Read before trusting any prose about defaults |
| **[NEXT_WORK.md](NEXT_WORK.md)** | The decision list, in order, with the experiments that settle each item |

## Provenance tags

Used throughout this folder:

| Tag | Means |
|---|---|
| **[verified]** | read directly out of `src/` or produced by a command run on 2026-12-02 |
| **[build]** | confirmed by the Release build or `-selftest` in this session |
| **[spec]** | from `Docs/general_wxr/` or the XrApi documentation |
| **[runtime]** | from the WinlatorXR Java/native source, with the branch named |
| **[owner]** | requires the headset and the owner's judgement |
| **[unverified]** | an assumption or a stale doc claim; do not build on it |

## Standing rules inherited unchanged

- **Hard scope is XrApi 0.4 and 0.5.** No 0.6/0.7, no binary packets, no
  dynamic spaces, no drawn sync pixel. AER/SBS presentation of captured windows
  is supported (flat per-eye quads, no projection/reprojection). The tool is a
  relay, not a runtime replacement.
- **Never ship the relay in place of a device test.** It cannot answer comfort,
  latency, device frame time, or the sync pixel.
- **One change per restart or deploy**, and diagnostics behind `-verbose` only.
- **The owner's rig is data, not clutter.** `VD2XrAPI05.layout` next to the exe
  holds the saved flat/VR layouts and presentation preferences; do not delete it
  to "clean up".
- **Build stamp first.** The relay logs `__DATE__ __TIME__` on line 1; check it
  before believing a result.
- **Do not relitigate the shared choices** in `Docs/general_wxr/CLAUDE.md`
  (0.4/0.5 target, direct modding, keep the game's renderer, measure on device)
  unless the owner asks.

## What this folder is not

- **Not a user manual.** The root `README.md` and `Release/README.txt` are for
  the person running the exe; this folder is for the agent maintaining it.
- **Not a second protocol specification.** `WIRE_AND_PORTS.md` records what
  this implementation emits and consumes; `Docs/general_wxr/XRAPI_V0_4_DESC.md`
  remains the shared protocol reference.
- **Not a device report.** No claim here has been re-verified on the Quest 3
  since the standalone extraction.

## What changed in `general_wxr`

The haptics fact is general to every XrAPI client:

- `Docs/general_wxr/XRAPI_V0_4_DESC.md` section 4 now says the 7278 value is an
  **amplitude/level** and explains the fixed internal duration and the 0.1/frame
  decay. It explicitly corrects the old "duration in frames" claim.
- `Docs/general_wxr/README.md`'s "Haptics never stop" row now says the same.

The relay's own haptics mapping was **not** changed: the owner confirms the
current feel works, so it is parked. The general note is source-level only.

One tool-specific paragraph was also brought up to date:

- `Docs/general_wxr/VD2XRAPI05.md`'s presentation paragraph now describes the
  current built-in two-panel rig instead of the old 58-degree plane.

See `DOC_DRIFT.md` for the source citations.
