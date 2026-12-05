# WIRE_AND_PORTS — this relay's emit/consume contract

Short version for whoever maintains the relay. The shared protocol reference
is `Docs/general_wxr/XRAPI_V0_4_DESC.md`; this page records only what **this
implementation** emits and consumes. Verified against `src/xrapi.cpp`,
`src/main.cpp` and `-selftest` on 2026-12-05. **[verified]** unless tagged.

## Outbound — relay → `127.0.0.1:7872` (one ASCII line/packet)

### 0.4 — 32 tokens

```
client0 <29 values> <19 button chars> <Immersive SBS>
```

Values (tokens 1–29): L quat `%.3f`, L stick `%.1f`, L pos `%.3f`, R quat,
R stick, R pos, HMD quat, HMD pos, IPD `%.4f`, FOVX `%.2f`, FOVY `%.2f`,
`HMD_SYNC` **integer `%d` 0..255**. Then 19 `T`/`F` chars (token 30), then
the 2-char flag token (token 31, `FF` default). `client0` is a prefix —
parsers match loosely. No HMD-name token (the tester adds `META`; the
runtime does not). Parsers must ignore trailing tokens.

Button order (19): L_GRIP L_MENU L_STICK_PRESS L_STICK_L/R/U/D L_TRIGGER
L_X L_Y R_A R_B R_GRIP R_STICK_PRESS R_STICK_L/R/U/D R_TRIGGER.

### 0.5 — 41 tokens

```
client0 <29 values> <19 buttons> <9 suffix> <Immersive SBS>
```

Suffix **before** flags (tokens 31–39): `HMD_ALTITUDE` (STAGE-space Y if a
STAGE space exists, else base Y; from the raw pose, not recentered),
`LG_QX..QW`, `RG_QX..QW` (grip quats only; aim fallback), all `%.3f`.
`-flags-before-suffix` reverses tail order for old-brief parsers only —
runtime order is suffix-then-flags because `XrInput` does
`encode(...) + getFlags()`. **[runtime]** Token contract: 0 prefix,
1–29 values, 30 buttons, 31–39 suffix, 40 flags.

Value rules: OpenXR as-is (right-handed, +Y up, metres, one base space);
no flips unless `-flipX/Y/Z` (true mirror, diagnostic only); every quat
normalised, degenerate → identity, never `0,0,0,0`; loss holds last pose
and zeroes that hand's buttons/sticks; `R` recenters yaw+XZ (height kept);
hand-roll fix (on) is 180° local-Z on the outgoing packet only.

## Ports

| Version | Out | 7278 `HMD_STATE` in | 7728 input in | `-extra-ports` |
|---|---|---|---|---|
| 0.4 | 7872 | open | **closed** | ignored |
| 0.5 | 7872 | open | open | honoured |

Real runtime sends each packet to **both** 7872 and 7873; relay sends to
the single `-port-out`. Second instance: `-port-out 7873 -port-in 7279
-port-input 7729`. `SO_REUSEADDR` deliberately unset — a bind failure is a
config error, logged as such. Never run relay + `XrAPIUDPTester` on 7872
at once.

## Inbound 7278 — `HMD_STATE`

```
L_HAPTICS R_HAPTICS MODE_VR MODE_3D HMD_FOVX HMD_FOVY
```

- `MODE_VR` (0/1/2/3): **logged only**. Relay keeps sending even on 0
  (real runtime would stop — deliberate dev difference) and never lets it
  drive presentation; flat/immersive is the player's choice.
- `MODE_3D` (0 mono, 1 SBS, 2 AER, -1 user): selects **content format**
  for the relay's presentation only. Flat always shows the full captured
  image; immersive SBS = two half quads; immersive AER = double-wide living
  texture, new eye written, other eye held; green `(5,5)` → mono immersive
  fallback. Sync pixel consulted only for game-**window** captures.
- FOV pair: degrees, as sent by the mod; logged, not acted on beyond that.

### Haptics — PARKED, do not change casually

Relay (`ApplyHaptic`, `main.cpp:5856`): `duration = clamp(value,1,1000) ms`,
150 Hz, amplitude 1.0, on by default. Runtime source: the 7278 value is an
**amplitude/level** — `XrHaptics` passes it as intensity with a *fixed*
internal duration (1 ms pulse on `main`, ~1 s on `cmod_bionic`), decaying
0.1/frame; only values > 0 are stored. **[runtime]**

Owner confirms the relay feel works. **Do not change the mapping (or the
README wording) without a hardware A/B** sending 0.5 / 1.0 / 30 and
comparing relay vs device. The shared correction is already folded into
`general_wxr/XRAPI_V0_4_DESC.md` §4 — general fact stays there; relay
behaviour stays parked here.

## Inbound 7728 — `XSERVER_INPUT` (0.5 only)

Raw datagrams queued under a mutex (cap 256, ≤64 drained/frame), parsed on
the main thread in `ProcessInputApi` (`main.cpp:6002`).

- `K,<codes>`: Java `Byte.parseByte` semantics (−128..127, no whitespace/
  junk). Invalid → `KEY_NONE`, logged, skipped. Forwarding (opt-in):
  press together, 50 ms hold, release together.
- `M,<5 bools>`: L, R, Middle, ScrollUp, ScrollDown. Tolerant default
  (true: `1`, `true`/`True`/`TRUE`, `T`; missing trailing = false; unknown
  = false marked `?`). `-strict-parse` = `Boolean.parseBoolean` (only
  literal `true`, case-insensitive): `M,1,…` → L=0. **[verified by -selftest]**
- `FORCE_VDWXR_VR,1|0`: sets face-locked VR / flat directly. Logged + tray
  balloon. 0.5 only (0.4 never opens 7728).

`-forward-input` (off by default): X11→Win32 `SendInput`, scancodes with
VK fallback, US layout, focused window only, UIPI/anti-cheat limits apply,
50 ms hold blocks the loop briefly (runtime parity). Table ends at
`KEY_DEL(119)` like `XKeycode.java`; 127 is `KEY_NONE`.

## Deterministic checks

```powershell
.\bin\x64\Release\VD2XrAPI05.exe -selftest       # 32/41 tokens, PASS lines
powershell -ExecutionPolicy Bypass -File .\test\sniff_xrapi.ps1   # live 7872
powershell -ExecutionPolicy Bypass -File .\test\send_inputapi.ps1 # K/M quirks
powershell -ExecutionPolicy Bypass -File .\test\send_state.ps1 -Haptics 30 -FovX 100
```

`sniff_xrapi.ps1` binds 7872 itself — stop any other owner first, or use
`-Port 7873` against a second instance.
