<p align="center">
  <img src="ios/Assets.xcassets/LoaderIcon.imageset/LoaderIcon.png" width="112" height="112" alt="BezWrite" />
</p>

<h1 align="center">BezWrite</h1>

<p align="center"><strong>Load. Make it yours.</strong><br />A focused iOS loader and read-only HUD for Standoff 2.</p>

<p align="center">
  <img alt="Version 0.4.5" src="https://img.shields.io/badge/0.4.5-D0BCFF?style=for-the-badge&labelColor=08080A&color=D0BCFF" />
  <img alt="TIPA package" src="https://img.shields.io/badge/TIPA-78E5BF?style=for-the-badge&labelColor=08080A&color=78E5BF" />
  <img alt="arm64 and arm64e" src="https://img.shields.io/badge/arm64%20%2B%20arm64e-A6C8FF?style=for-the-badge&labelColor=08080A&color=A6C8FF" />
</p>

## What it is

BezWrite is a standalone iOS loader with a Material 3 Expressive-inspired
interface, a separate HUD host, and a bounded read-only snapshot pipeline.
The loader waits for a real HUD readiness response before opening the game.

The interface has two themes:

- **Light** — a bright surface with deep text, crisp borders, and visible
  accent shapes.
- **OLED** — true-black canvas, high-separation accents, glowing rings, and
  stronger background texture for OLED screens.

Both themes use expressive motion by default. iOS **Reduce Motion** always wins
and disables repeating ambient animations and transition movement.

## Launch flow

1. Install the TIPA using the package manager available in your environment.
2. Open BezWrite and press **Load**.
3. BezWrite starts its HUD host and waits for `READY` over the readiness pipe.
4. After the real readiness response, the loader requests `standoff2://`.
5. Use the HUD menu for the session view and the loader's **Меню** button for
   diagnostics and stopping the HUD.

## Architecture

```text
UIKit loader
  └─ HUDLaunchFlow → HUDHost → readiness pipe → Standoff 2 URL
                         └─ BezWriteViewController
                              ├─ MachReader / task port
                              ├─ ProfileLoader / UUID gate
                              ├─ CaptureWorker / bounded snapshots
                              ├─ RecoveredRemaster or generic decoder
                              └─ ImGui → Metal → HUD
```

The capture layer validates module identity, address arithmetic, read limits,
frame age, list stability, and finite numeric values before a frame reaches the
overlay.

## Build

### Portable checks

Requirements: C++20, GNU Make, and Python 3.9+.

```sh
make -j4 verify
```

The portable suite covers core readers, profiles, transforms, worker lifecycle,
appearance migration, startup state machines, UI draw data, source auditing,
and archive packaging checks. CI also runs AddressSanitizer and Undefined
Behavior Sanitizer with leak detection.

### iOS TIPA

Requirements: macOS, Xcode with the iOS SDK, CMake 3.24+, and Python 3.9+.

```sh
bash BUILD_IOS.command iphoneos
```

The script builds `arm64` and `arm64e`, signs the app with the supplied
entitlements, verifies the bundle, and creates:

```text
dist/BezWrite-0.4.5.tipa
```

The GitHub Actions artifact contains the TIPA only.

## Verification boundary

The repository has broad host and package coverage. It does **not** claim that
the HUD has been proven on every iPhone or jailbreak environment.

- The latest recorded device run still stops at `posix_spawn: EPERM` before
  `hud.entry`.
- The recovered profile targets Standoff 2 1.2.0 build 183190.2 and checks a
  `UnityFramework` UUID, but UUID equality does not prove every pointer chain
  or layout.
- Real device HUD startup, live UnityFramework layout, VoiceOver behavior,
  and on-device animation smoothness require device validation.
- Weapon/ammo decoding, full skeleton decoding, reliable visibility/occlusion,
  input synthesis, memory writes, and injection are outside this project.

## Project map

| Path | Purpose |
| --- | --- |
| `core/` | bounded snapshots, recovered decoder, state, appearance |
| `ios/` | loader, HUD host, Mach adapter, UIKit, Metal, diagnostics |
| `ui/` | menu, profiles, overlay, artwork and widgets |
| `profiles/` | JSON profile data |
| `tests/` | portable, packaging, and Apple-host checks |
| `tools/` | source audit and TIPA packaging |
| `docs/` | design notes, validation boundaries, and historical reports |

## Licenses

Third-party notices for Dear ImGui, stb headers, Inter, Android font assets,
TrollSpeed HUD hosting references, and the embedded equipment font subset are in
[`THIRD_PARTY_NOTICES.txt`](THIRD_PARTY_NOTICES.txt). Those notices remain part
of the app bundle and source distribution.

BezWrite is not affiliated with or endorsed by Standoff 2, Valve, or any other
third-party game or rights holder referenced by an asset notice.
