# Active task: video fixes, 0.4.2 (10)

User requests: inspect attached video, remove loader weapon decorations (keep ESP
icons), appearance only accent + AMOLED/light, no system mode, TIPA only.
Preserve supplied icon and https://t.me/BezWrite. No delegation requested.

Base head d72094df781a238e126fa9b15827d05d61f3f43c on
f6dzrvwp29-cmd/BezWrite, codex/background-hud-ios-build.
Build 9 run 52396438959 succeeded, including actual asset-catalog metadata.
Current build 10 changes: docs/VIDEO_FIX_BUILD_10.md. Portable make verify passed.
Next: commit, run Mac native tests + iPhone compilation/signature/assets verification,
then return TIPA-only artifact. Metal nil remains unverified on the phone.

# Previous work: 0.4.2

Latest request: use the supplied neon B icon for the application/loader and
change the loader Telegram link to https://t.me/BezWrite. Implemented as 0.4.2 (9).
The original RGB PNG is unchanged; AppIcon and LoaderIcon share Git blob
fb62c3fcf1e629eb422865df86f92d0de0c9c2ff. CMake compiles ios/Assets.xcassets.
Portable make verify passes. Next: iOS build and verification of generated icon metadata.

Request: better visuals, CS icons, a second loader tab for theme settings, fix errors, version 0.4.2 and build.

Repository: f6dzrvwp29-cmd/BezWrite, branch codex/background-hud-ios-build.
Starting head: ce8815da7694e2d891920e7d7f2801e6d4ac38a8.
Device reported by owner: iPhone 13 Pro Max, iOS 17.2.1, RootHide/Relaxin.
Previous builds 14/15 never obtained a macOS runner; Linux checks passed.
Metal nil on the phone is unresolved without the new diagnostic report. Do not claim a device fix.

Plan: docs/superpowers/plans/2026-12-28-v042.md.
Implement natively in this session; no delegation requested.

Verified artwork source: Kovizim/CsGoFont testl9.ttf, Git blob a9898a0cdf8b1e9d25878071d77cb3076dbef018.
Inspected the actual font contact sheet: W=AK silhouette, Z=AWP, A=Deagle, S=M4, &=eye, !=crosshair, *=sliders, +=gears, j=grenade.
Intermediate font is in .build/cs-source.ttf, not a deliverable.

Implemented: appearance parser/palettes, app-owned persistence, Launch/Appearance tabs,
CS equipment glyph subset, menu theme integration, label/bar polish and version 0.4.2 (8).
Portable make verify passes, including all 15 palette/mode combinations and real glyph coverage.
Native appearance/export tests are present but require macOS. Runner changed to documented macos-latest.
Initial 0.4.2 commit: 474fa3fd33fe4a6d6e39d4d5382bac67743fa806; run 16 queued, Linux checks passed.
Software rendering of actual ImGui draw data exposed low-contrast unchecked boxes in light mode.
Fixed checkbox borders/check marks, icon contrast, native glyph fitting and configured export-button titles.
Final functional commit: 91118688c1867e947e36b2d194a760298383ad83.
Run 17: 52364440533 completed successfully. Linux checks, native macOS checks, iOS build, strict codesign verification, IPA/TIPA verification and artifact upload all passed.
Artifact: BezWrite-0.4.2-ipa-tipa, ID 18076799777, 990554 bytes.
Artifact digest: sha256:496c4d8f81d72b5d38d761dc5a7fa19ba9ed36ba0da74499962074a115a5643c.
Built version: 0.4.2 (8). No device runtime claim: prior Metal nil needs a diagnostic log from the new installed build.
Next: owner installs the artifact and uses Share log if Metal/HUD startup still fails.
