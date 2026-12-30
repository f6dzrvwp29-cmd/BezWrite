# Current task: 0.4.9

Root causes found from `BezWrite-diagnostics.txt` (iPhone14,3, iOS 17.2.1 / 21C66,
version 0.4.8, UID/EUID 501, TrollStore / TrollStore Lite target):
1. `ios/BezWrite.entitlements` contained `com.apple.private.cs.debugger`, which is
   one of the three entitlements banned on A12+ iOS 15+ without a PPL bypass.
2. `com.apple.private.security.container-required` was set to a bundle-ID string
   alongside `no-sandbox` + `platform-application`, while `AppDataContainers` and
   `file-read-data` were missing, leaving the app sandboxed (causing `access(X_OK)`
   and `posix_spawn` to return `EPERM` and `CFPrefsPlistSource` to log sandbox denials).
3. `com.apple.private.persona-mgmt` and root-persona spawn (`persona=99`,
   `POSIX_SPAWN_PERSONA_FLAGS_OVERRIDE=1`, `uid=0`, `gid=0`) were absent, so HUD
   could not launch as root.
4. `task_for_pid-allow` was missing from entitlements and `MachReader::attach` had
   no `processor_set_tasks` fallback when `task_for_pid` fails.

Changes in 0.4.9:
- Fixed `ios/BezWrite.entitlements` for TrollStore and TrollStore Lite: removed
  `com.apple.private.cs.debugger` and string `container-required`; added
  `com.apple.private.security.storage.AppDataContainers`, `com.apple.private.persona-mgmt`,
  `file-read-data`, `task_for_pid-allow`, HID dispatch/filter, jetsam/memorystatus,
  and SpringBoard notification/background entitlements.
- Implemented forced root persona spawn (`uid=0, gid=0`) in `ios/HUDHost.mm` with
  diagnostic `csops`/`sandbox_check` telemetry, inherited-identity fallback if persona
  spawn is rejected, secondary `setgid(0)/setuid(0)` check in `BWRunHUD`, and `0666`
  lockfile permissions so root HUD and mobile app share the lock cleanly.
- Added `processor_set_tasks` fallback in `ios/MachReader.cpp`.
- Updated `tools/check_sources.py` and `.github/workflows/build-ios.yml` entitlement
  assertions, bumped version to 0.4.9, and regenerated `SHA256SUMS`.
