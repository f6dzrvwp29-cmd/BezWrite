# Current task: 0.4.8

Request accepted: diagnose the new log and correct ordinary startup, storage and
logging errors without Apple-protection or anti-cheat bypasses or privilege escalation.
Work directly on main; raise version after fixes and build via GitHub Actions.
Base: 0bda218f225f03215605e8d34a5a1ce2d3a48fb9 (0.4.7).

Input: BezWrite-diagnostics.txt, SHA-256
 eb7a81057ffb4f76af9cc21326a71b15b9c845ff803f7ed144f5eda4be4125d5.
iPhone14,3, iOS 17.2.1 (21C66), version/build 0.4.7, UID/EUID 501.
Four permission-denied spawns; three within one second. No hud.entry.
failedWrites=0, evictedMemoryEvents=0. Storage failures are not indicated.
Executable mode 493 decimal is 0755, but Foundation executable check reports 0.
Installed UUID cddb1dab-280b-30d3-a610-9a57a19011a6 differs from both slices
in the delivered 0.4.7 TIPA: arm64 51dce981-3edc-3cf6-aa91-32fe1dc66962,
arm64e aeb23d62-8c9d-358f-90a3-2b46408b5b8f. Cause of mismatch unknown.
This does not establish a signing/sandbox/launch-policy cause for EPERM.

Changes: five-second user retry delay after EPERM/EACCES, access(X_OK) errno
and octal mode reporting, checked pipe CLOEXEC setup, source revision/manifest
stamping in generated Info.plist and diagnostic event. CI verifies the stamp.
Added deterministic retry-gate tests. Version 0.4.8. No offsets changed.

Next: regenerate manifest, local verification, push main, follow GitHub Actions,
inspect/download TIPA. Device startup and removal of EPERM remain unverified.
