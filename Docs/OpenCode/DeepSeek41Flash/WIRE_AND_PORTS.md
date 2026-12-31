# WIRE_AND_PORTS — what goes out and what comes back

This is what **this implementation** emits and consumes, verified against
`src/xrapi.cpp`, `src/main.cpp` and the self-test on 2026-12-29 (wire unchanged
since 2026-12-02). The shared protocol reference remains
`Docs/general_wxr/XRAPI_V0_4_DESC.md`; this page exists so an agent does not
have to re-derive the relay's exact behaviour. `-no-pointer` is local
presentation/input scoping only (blocks controller mouse relay into an XrAPI
game projection; relay/desktop UI stays live) and does not change any wire
field or port.

## 1. The outbound packet (relay → 7872)

One ASCII line per packet, space-separated, no commas, no scientific notation.
Real captures start with `client0`. The runtime's encoder does not append an HMD
name token; the official UDP Tester appends `META`, so a tester capture is not
the runtime wire.

### 1.1 V0.4 — 32 tokens

```
client0 <29 values> <19 button chars> <Immersive SBS>
```

| Token | Field | Format |
|---:|---|---|
| 0 | `client0` | literal prefix |
| 1–4 | `L_QX L_QY L_QZ L_QW` | `%.3f` |
| 5–6 | `L_THUMBSTICK_X L_THUMBSTICK_Y` | `%.1f` |
| 7–9 | `L_X L_Y L_Z` | `%.3f` |
| 10–13 | `R_QX R_QY R_QZ R_QW` | `%.3f` |
| 14–15 | `R_THUMBSTICK_X R_THUMBSTICK_Y` | `%.1f` |
| 16–18 | `R_X R_Y R_Z` | `%.3f` |
| 19–22 | `HMD_QX HMD_QY HMD_QZ HMD_QW` | `%.3f` |
| 23–25 | `HMD_X HMD_Y HMD_Z` | `%.3f` |
| 26 | `HMD_IPD` | `%.4f` |
| 27 | `HMD_FOVX` | `%.2f` |
| 28 | `HMD_FOVY` | `%.2f` |
| 29 | `HMD_SYNC` | `%d` (integer 0..255) |
| 30 | 19 button characters | one `T`/`F` token |
| 31 | `Immersive SBS` | `FF` by default |

### 1.2 Button order

Exactly 19 characters, in this order:

```
L_GRIP L_MENU L_THUMBSTICK_PRESS
L_THUMBSTICK_LEFT L_THUMBSTICK_RIGHT L_THUMBSTICK_UP L_THUMBSTICK_DOWN
L_TRIGGER L_X L_Y
R_A R_B R_GRIP R_THUMBSTICK_PRESS
R_THUMBSTICK_LEFT R_THUMBSTICK_RIGHT R_THUMBSTICK_UP R_THUMBSTICK_DOWN
R_TRIGGER
```

The runtime's `getFlags()` prepends a space, so the 0.4 tail is
`...<19 buttons> FF`. The official tester sends 21 unbroken characters;
parsers that collect `T`/`F` across whitespace handle both.

### 1.3 V0.5 — 41 tokens

```
client0 <29 values> <19 button chars> <9 suffix values> <Immersive SBS>
```

The suffix comes **before** the flag token. `XrInput` does
`xrAPI.encode(axes, buttons, 0) + xrAPI.getFlags()`, and
`XrVersion05.encode()` already contains the suffix. The brief's "append to the
complete V0.4 packet" wording would put it after the flags; that is not the
runtime and `-flags-before-suffix` exists only to feed a parser written against
that wording.

| Token | Field | Format |
|---:|---|---|
| 0 | `client0` | prefix |
| 1–29 | as 0.4 | mixed |
| 30 | 19 buttons | `T`/`F` |
| 31 | `HMD_ALTITUDE` | `%.3f` |
| 32–35 | `LG_QX LG_QY LG_QZ LG_QW` | `%.3f` |
| 36–39 | `RG_QX RG_QY RG_QZ RG_QW` | `%.3f` |
| 40 | `Immersive SBS` | `FF` default |

- `HMD_ALTITUDE` is HMD Y in **STAGE** space when a STAGE space exists,
  otherwise HMD Y in the base space. It is computed from the raw HMD pose, not
  the recentered one.
- `LG`/`RG` are **grip quaternions only**, no position. If a grip pose is
  unavailable, that hand's aim quaternion is used.
- Token positions are the contract: **0 = prefix, 1–29 = values, 30 = buttons,
  31–39 = suffix, 40 = flags.**

## 2. Value rules

- OpenXR poses are sent as-is: right-handed, +Y up, metres, one base space for
  HMD and controllers.
- **No axis flips by default.** `-flipX/-flipY/-flipZ` are a true mirror for
  diagnosis (position axis negated, the other two quaternion vector components
  negated). Do not leave them on.
- **Every quaternion is normalised before sending.** A degenerate quaternion
  becomes identity `0,0,0,1`; `0,0,0,0` is never sent.
- **Tracking loss holds the last good pose.** That hand's buttons and sticks go
  false/zero; the loss is logged at most once per two seconds.
- **`HMD_IPD`** is the distance between the two eye positions, fallback `0.063`.
- **`HMD_FOVX/Y`** are `angleRight-angleLeft` / `angleDown-angleUp` in **degrees**,
  fallback `90/90`. A client that expects tangents will mis-project.
- **`HMD_SYNC`** starts at 0, increments by one per **successfully sent** packet,
  and wraps at 256 (values 0..255). It is `%d`, not `0.000`. SixDOFinator parses
  it with `int.TryParse` and busy-waits until it changes, so this is not
  cosmetic.
- **Software recenter (`R`)** sets the current HMD yaw and XZ as the origin for
  all subsequent HMD/aim/grip poses. Height is unchanged, and `HMD_ALTITUDE` is
  not recentered.
- **Hand roll fix** (`-hand-flip-z`, on by default; `-no-hand-flip-z` disables)
  applies a 180° local-Z roll to both aim and grip quaternions **after** recenter
  and **before** normalisation. It affects the outgoing packet only; markers and
  panel gestures keep the raw orientation.
- **`Immersive`/`SBS`** are `F,F` by default. They exist for testing the
  runtime-owned presentation paths; the relay's own presentation does not use
  them.

## 3. Ports

| Version | Tracking out | `HMD_STATE` in | `XSERVER_INPUT` in | Extra InputAPI |
|---|---|---|---|---|
| 0.4 | `7872` | `7278` | **closed** | ignored |
| 0.5 | `7872` | `7278` | `7728` | `-extra-ports` |

- The real runtime sends every packet to **both** 7872 and 7873; the relay sends
  to the single `-port-out` target.
- A second instance must change both receive ports as well:
  `-port-out 7873 -port-in 7279 -port-input 7729`.
- `SO_REUSEADDR` is deliberately not set. A bind failure is a configuration
  error and is logged as one.
- Do not run the relay and `XrAPIUDPTester` on 7872 at the same time; both want
  the tracking port.

## 4. Inbound 7278 — `HMD_STATE`

The relay parses up to six floats and logs modes/FOV once per second:

```
L_HAPTICS R_HAPTICS MODE_VR MODE_3D HMD_FOVX HMD_FOVY
```

- `MODE_VR`: `0` disabled, `1` VR, `2` screen mode, `3` screen + mouse. The relay
  **logs** it; it does not stop sending and does not drive presentation. Flat
  vs immersive stays the player's/agent's choice.
- `MODE_3D`: `0` none, `1` SBS, `2` AER, `-1` user controlled. This selects the
  **content format** used by the presentation:
  - flat mode always shows the full captured image as one panel (no 3D);
  - immersive SBS splits the image into two half-width eye quads;
  - immersive AER uses a double-wide living texture and holds each eye's last
    image;
  - `0`/`-1` = mono immersive.
- `HMD_FOVX/Y`: the FOV the mod is rendering with, in degrees.
- The relay accepts any finite value for these fields; it does not require the
  mod to send anything. A missing 7278 listener is not fatal.

### 4.1 Sync pixel for AER/SBS

The relay reads the single captured pixel at `(5,5)` on each new game-window
frame while `MODE_3D` is 1 or 2:

- **blue > 0** = this frame is for the **left** eye; otherwise right;
- **green > 0** = not AER/SBS; fall back to mono immersive;
- the pixel is read, not drawn, and red is not used for frame sync.

The sync pixel is only consulted when the main capture is a game **window**;
a desktop/monitor capture stays mono. If the game window closes, the relay
drops to flat mode.

**Force Monocular VR** is a presentation preference, not a wire mode. In
immersive AER or SBS it keeps the chosen eye and chops the other half. SBS
still arrives at full frame rate; AER consumes only the chosen eye's frames, so
it runs at that eye's lower rate. Flat mode is unaffected.

## 5. Haptics — current mapping, parked

### 5.1 What the relay does

`ApplyHaptic()` (`main.cpp:5872`) does:

```
duration = clamp(value, 1.0, 1000.0) milliseconds
frequency = 150 Hz
amplitude = 1.0
```

So `L_HAPTICS`/`R_HAPTICS` are interpreted as a **duration in milliseconds**,
and the strength is always full. The owner reports this feels right in the
headset, so it is the verified behaviour for now. The root README and Release
README describe the relay mapping; `test/send_state.ps1` still has an older
"frames" comment.

### 5.2 What the runtime source does

Source read on 2026-12-02:

- **`main`** (`WinlatorXR-private`, commit `9af9ec77`, 2026-11-18):
  `XrHaptics.defineHaptics()` reads the 7278 value and calls
  `vibrateController(1, i, value)` — **duration 1, intensity `value`**. The
  native `XrInputProcessHaptics` now converts duration to milliseconds, so each
  positive value produces a **1 ms pulse at amplitude `min(value,1)`**, and the
  Java side decays the stored value by **0.1 per frame**. A value of `1.0`
  therefore fades over about ten frames; `0.5` over about five. Sending the
  value every frame sustains it.
- **`cmod_bionic`** (public branch): the same `XrHaptics` call, but the native
  `input.c` still treats the internal duration as **seconds** and does not clamp
  amplitude. A positive value therefore produces a roughly **1-second** pulse at
  amplitude `value`; values above 1 are passed through (OpenXR expects 0–1).

In both branches the 7278 value is an **amplitude/level**, not the duration.
The native `VibrationChannelDuration` is filled from the Java caller's fixed
duration, not from the 7278 value.

### 5.3 Status: parked

The relay's mapping is value → duration with amplitude fixed at 1; the runtime
source uses value → amplitude with a fixed pulse. The owner has verified the
relay's feel works, so **do not change `ApplyHaptic()` or the README mapping
without an A/B on hardware**. Tracking is unaffected.

If the mapping is ever revisited, the practical differences are: a mod sending
`0.5` gets a 1 ms full-strength tap from the relay but a half-amplitude pulse
(1 ms on `main`, 1 s on `cmod_bionic`) on the device; a mod sending `30` gets a
30 ms full-strength buzz from the relay but a longer full-amplitude pulse on
the device; and the relay does not reproduce the runtime's 0.1/frame fade.

**Shared docs corrected:** `Docs/general_wxr/XRAPI_V0_4_DESC.md` and the
`general_wxr/README.md` symptom table no longer call this a duration in frames.
That source-level note is general and stays; it is not a request to change this
relay now.

## 6. Inbound 7728 — `XSERVER_INPUT` (0.5 only)

Each datagram is queued raw under a mutex and parsed on the main thread. The
queue is capped at 256 messages; at most 64 datagrams are drained per frame.

### 6.1 `K,<codes>`

```
K,50,38          press SHIFT_L and A together
```

- Each id is parsed with Java `Byte.parseByte` semantics: optional sign, decimal
  digits, `-128..127`, no whitespace and no trailing junk.
- Invalid or out-of-range ids become `KEY_NONE`, are logged, and are skipped.
- An empty message, or one with no valid codes, is logged and does nothing.
- With `-forward-input`, all mapped keys are pressed together, held **50 ms**,
  then released together.

### 6.2 `M,<5 booleans>`

```
M,1,0,0,0,0
M,true,false,false,false,false
```

Order: `BUTTON_LEFT`, `BUTTON_RIGHT`, `BUTTON_MIDDLE`,
`BUTTON_SCROLL_UP`, `BUTTON_SCROLL_DOWN`.

- **Tolerant default:** true = `1`, `true`, `True`, `TRUE`, `T`; false = `0`,
  `false`, `False`, `FALSE`, `F`. Missing trailing values are false. An unknown
  token is false and marked `?` in the log.
- **`-strict-parse`:** only literal `true`, case-insensitive, is true. `M,1,...`
  is `L=0`, matching `Boolean.parseBoolean`. This flag exists to test mods
  written against that quirk.
- With `-forward-input`, mouse buttons are level state: down on a false->true
  edge and up on a true->false edge (no 50 ms pulse, so drags work); wheel
  entries emit one tick on a false->true edge. Held buttons are released on
  clean shutdown.

### 6.3 `FORCE_VDWXR_VR,1|0`

Sets presentation mode directly from an agent/script: `1` = face-locked VR,
`0` = flat desktop. The value `true`/`on` also counts as on. Logged and shown as
a tray balloon. This is **0.5 only**, because 0.4 does not open 7728.

### 6.4 Forwarding limits

`-forward-input` is opt-in because a stray `K,`/`M,` would otherwise type into
whatever has focus. It is:

- **US layout only**;
- **focused window only** (if the relay console has focus, forwarded keys can
  reach it and trigger `Q`/`R`/`S`; use `-no-hotkeys` or keep the game focused);
- blocked by UIPI against elevated windows;
- ignored by some anti-cheat/raw-input games.

The mapping table lives in `input_forward.cpp`; it ends at `KEY_DEL(119)`, like
`XKeycode.java`, so anything else is `KEY_NONE`.

## 7. Deterministic checks

```powershell
# Encoder, no runtime:
.\bin\x64\Release\VD2XrAPI05.exe -selftest
# expect 0.4 = 32 tokens, 0.5 = 41, order PASS, precision PASS,
# legacy tail PASS, input parsing PASS, selftest PASS

# Live packet:
powershell -ExecutionPolicy Bypass -File .\test\sniff_xrapi.ps1
# token count, HMD position, HMD_SYNC, flag token, per-field precision

# InputAPI quirks:
powershell -ExecutionPolicy Bypass -File .\test\send_inputapi.ps1
# K,50,38 ; M,1,0,0,0,0 ; M,1,0 ; K,999 ; K,abc

# Haptics/modes/FOV:
powershell -ExecutionPolicy Bypass -File .\test\send_state.ps1 -Haptics 30 -FovX 100
```

`sniff_xrapi.ps1` binds 7872 and prints the first five packets, then every 30th;
it decodes 0.4/0.5 by token count and reports the precision of the pose, stick,
IPD, FOV and sync tokens. Because it binds the receive port, stop any mod or
tester that already owns 7872 first, or pass `-Port 7873` for a second
instance.

## 8. Cross-references

- Shared protocol: `Docs/general_wxr/XRAPI_V0_4_DESC.md`.
- Shared tool description: `Docs/general_wxr/VD2XRAPI05.md`.
- Shared upgrade notes: `Docs/general_wxr/XRAPI_UPGRADE.md` (0.6/0.7 are
  documented there and deliberately not implemented here).
- Client quirks: `Docs/general_wxr/TIPS.md` and `README.md`.
