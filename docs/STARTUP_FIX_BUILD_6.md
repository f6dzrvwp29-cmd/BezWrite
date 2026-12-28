# Startup corrections, build 6

Reported environment: iPhone 13 Pro Max, iOS 17.2.1, RootHide / Relaxin,
installed through TrollStore Lite. The requested range remains iOS 15–17.3.1
with rootless and RootHide; this report does not verify that range.

The original HUD startup opened Documents/.BezWrite.hud.lock with O_CREAT,
but never created Documents. O_CREAT cannot create a missing parent directory.
That failure is reproducible with ENOENT on a fresh data directory. Startup
now prepares Documents in the app process before launching the HUD, and menu
startup uses the same preparation. Existing profiles are preserved. No new
permissions or fallback paths are requested. Lock-open failures now include
errno; a permission failure is distinct from a missing directory.

The Metal message previously interpreted a nil MTLCreateSystemDefaultDevice
result as hardware incompatibility. That inference was incorrect. The message
now identifies the failed API, iOS version, effective UID and whether this is
the app or the HUD. Metal availability is still required: there is no renderer
fallback and the device-specific cause of the reported nil result is unresolved.
No device-side Metal fix or full RootHide compatibility is claimed.

Verification performed on Linux:

- Reproduced ENOENT when opening the old HUD lock path under missing Documents.
- The storage regression fails when directory creation is removed.
- `make -j2 verify`: C++ checks, source audit and both Python archive tests pass.
- Storage checks cover first launch, nested parents, writable lock location,
  repeated launch, preservation of profiles, file conflicts, empty and relative paths.

UIKit / Metal runtime verification requires the installed build on the phone.
The footer shows 0.4.1 (6) to distinguish this build from the reported version.
