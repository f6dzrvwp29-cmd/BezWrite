# Device launch failure, BezWrite 0.4.5

Source inspected: `e2a4080764c9d33960d8d6dbddbf3c7b431279bd` (`main`).
Input: `BezWrite-diagnostics.txt`, exported 2026-12-29 20:25:08 +0000.
Device reported by the log: iPhone14,3, iOS 17.2.1 (21C66), UID/EUID 501.
The log contains no executable hash or source revision. Matching version strings
do not establish that the installed executable matches this source revision.

## Confirmed observations

- At 20:24:54 and 20:24:56 UTC all recorded spawn preparation calls return 0.
- `posix_spawn` returns 1 (`EPERM`) both times; there is no `hud.spawned`
  or `hud.entry` record.
- Child log files are empty. The parent creates them before attempting spawn.
- There is no crash report, exception backtrace, or evidence that Metal or the
  game's memory decoding ran in the failed child launch.
- The exported OSLog query is restricted to the current process. Its absence of
  matching messages cannot exclude a denial recorded by another system process.

## Changes

The EPERM message now identifies the failed process creation, preserves the
original stage and error, and describes the evidence needed to distinguish
signing, sandbox and launch-policy causes. Empty child logs explain their origin.
The OSLog report states its scope and correctly labels its mixed GPU/access
filter; the record counter no longer increments for an unreported 65th record.

These are diagnostic corrections. They do not establish or remove the device's
execution restriction. No privilege, identity or entitlement changes are made.

## Device verification required

1. Record the installation method and, if applicable, the active jailbreak and
   its version. Preserve the installed TIPA and its SHA-256/signing metadata.
2. Capture device system logs around one Load attempt, including messages from
   sandbox/signing/launch services referring to BezWrite and its executable.
3. If spawn is denied, verify that the loader displays the original error and
   does not request the game URL. Export diagnostics and check the new scope,
   counter label and empty-child-log explanation.
4. On an installation authorized by the OS to launch the HUD, verify
   `hud.spawned` -> `hud.entry` -> READY before the game URL request.

Only a device run can confirm launch behavior. Linux core tests cannot compile
UIKit code or reproduce iOS signing and launch policy.

## Extended diagnostics

Installation method reported by the operator: TrollStore, TIPA. TIPA alone does
not prove the installation method or identify the cause of an OS launch denial.
Upstream main was rechecked at e2a4080764c9d33960d8d6dbddbf3c7b431279bd.

- File cap: 4 MiB (previously 256 KiB); retention: 16 files (previously 8).
- In-memory fallback: 512 events, each with sequence, session UUID and monotonic
  elapsed seconds. Oversized messages are clipped on composed character boundaries.
- Executable identity: loaded Mach-O UUID, CPU/subtype, executable path. The UUID
  identifies a linked image, not its signature or a cryptographic content hash.
- Export: newest files first, at most 16 MiB of file payload plus headers and the
  bounded recent-event fallback. Skipped files and read failures are explicit.
- Write failures, evicted fallback events and total event counts appear in exports.
  Full files preserve existing bytes and reject new records; the in-memory fallback
  still records recent events. No destructive truncation or silent overwrite.
- Current-process OSLog: 300-second window, at most 512 matching records, oldest
  first. System-wide denial messages may remain inaccessible.
- Additional events: executable metadata before spawn, UIKit memory warnings,
  termination callback, snapshot persistence success/failure.

No environment variables, credentials or arbitrary device files are collected.
The report contains app paths and device/process metadata as before.
