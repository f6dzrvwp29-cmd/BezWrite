<p align="center">
  <img src="ios/Assets.xcassets/LoaderIcon.imageset/LoaderIcon.png" width="112" height="112" alt="BezWrite" />
</p>

<h1 align="center">BezWrite</h1>

<p align="center"><strong>Load. Make it yours.</strong><br />
RU/EN iOS loader and read-only HUD for Standoff 2.</p>

<p align="center">
  <img alt="Version 0.4.5" src="https://img.shields.io/badge/0.4.5-D0BCFF?style=for-the-badge&labelColor=08080A&color=D0BCFF" />
  <img alt="TIPA" src="https://img.shields.io/badge/TIPA-78E5BF?style=for-the-badge&labelColor=08080A&color=78E5BF" />
  <img alt="arm64 + arm64e" src="https://img.shields.io/badge/arm64%20%2B%20arm64e-A6C8FF?style=for-the-badge&labelColor=08080A&color=A6C8FF" />
</p>

## Русский

BezWrite — отдельный iOS loader с HUD-host, bounded read-only capture pipeline
и интерфейсом в стиле Material 3 Expressive. Перед открытием игры loader ждёт
подтверждение готовности HUD через readiness pipe.

В `Настройки` доступны:

- темы **OLED** и **Светлая**;
- пять акцентных цветов;
- язык **Русский / English**;
- фоновые expressive-эффекты;
- системная поддержка iOS Reduce Motion.

Акцент хранится в общем appearance state и используется loader и GUI HUD. Профили
и настройки сохраняются в обычном app-owned хранилище приложения через
`NSUserDefaults` и Documents/Application Support. Файлы не маскируются от игры.

## English

BezWrite is a standalone iOS loader with a HUD host, a bounded read-only capture
pipeline, and a Material 3 Expressive-inspired interface. The loader waits for a
real HUD readiness response before requesting `standoff2://`.

`Settings` includes:

- **OLED** and **Light** themes;
- five accent colors;
- **Русский / English** language selection;
- expressive background effects;
- iOS Reduce Motion support.

The accent is stored in one appearance state and shared by the loader and HUD
GUI. Profiles and settings use ordinary app-owned `NSUserDefaults` and
Documents/Application Support storage. Files are not hidden from the game.

## Launch flow

1. Install the TIPA in the supported environment.
2. Open BezWrite and press **Load** / **Запуск**.
3. The HUD host starts and reports `READY` through the readiness pipe.
4. The loader requests `standoff2://` only after readiness.
5. Use **Меню / Menu** for diagnostics, stopping the HUD, and the project link.

## Architecture

```text
UIKit loader
  └─ HUDLaunchFlow → HUDHost → readiness pipe → Standoff 2 URL
                         └─ BezWriteViewController
                              ├─ MachReader / bounded task-port reads
                              ├─ ProfileLoader / UUID gate
                              ├─ CaptureWorker / snapshot consistency
                              ├─ RecoveredRemaster or generic decoder
                               └─ BezGUI → Metal → read-only HUD
```

### BezGUI

Project UI code uses the `BezGUI` facade in `ui/BezGUI.hpp`. Dear ImGui remains
vendored behind that facade so the upstream implementation, ABI, and required
MIT attribution stay intact. The menu has no independent accent picker: its
accent follows the loader's persisted Settings state.

## Build

Portable checks:

```sh
make -j4 verify
```

iOS TIPA build on macOS:

```sh
bash BUILD_IOS.command iphoneos
```

The expected package is `dist/BezWrite-0.4.5.tipa` with `arm64` and `arm64e`.

## Safety and verification boundary

BezWrite remains read-only. It does not add target-memory writes, input synthesis,
touch aim, injection, root escalation, Apple restriction bypass, anti-cheat
bypass, hidden storage, or a no-ban guarantee.

The latest recorded device run still reports `posix_spawn: EPERM` before
`hud.entry`. UUID matching validates module identity only; it does not prove all
runtime layouts or pointer chains. Real device startup, live UnityFramework
compatibility, VoiceOver, and animation smoothness require device validation.

## Project link

Telegram: **[https://t.me/BezWrite](https://t.me/BezWrite)**

## Licenses

Third-party notices for Dear ImGui, stb headers, Inter OFL, Android font assets,
TrollSpeed HUD hosting references, and the embedded equipment font subset are in
[`THIRD_PARTY_NOTICES.txt`](THIRD_PARTY_NOTICES.txt).

BezWrite is not affiliated with or endorsed by Standoff 2, Valve, or any other
third-party rights holder referenced by an asset notice.
