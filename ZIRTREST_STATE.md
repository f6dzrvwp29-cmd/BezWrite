# Current task

Operator request: one branch for all work, raise version after fixes, build
substantial updates through GitHub Actions, fix issues from attached diagnostics.
Active branch: main. Previous diagnostics commits: ee5db13, 54b9bf6.
Release: 0.4.7. Source base: e2a4080764c9d33960d8d6dbddbf3c7b431279bd.

The new attachment is byte-identical to the previous 0.4.5 log:
SHA-256 c03bf5563eaa89696476a075ef4b3dec37abbc2a1ed8a2e90260146d7f5ab1bc.
iPhone14,3, iOS 17.2.1 (21C66), inherited UID/EUID 501. Two spawn attempts
return EPERM before hud.entry. Operator reports TrollStore installation.
No device system-wide denial record, installed executable, or crash dump supplied.
There is no evidence for a specific signing/sandbox/launch-policy cause.
No offsets or process-memory changes are part of this task.

Integrated expanded bounded diagnostics and clarified errors; see
docs/DIAGNOSTICS_045.md. Changed version in Info.plist and README; repository
workflow is recorded in AGENTS.md. No new branches are to be created.
Previous local make -j4 verify passed core checks and 14 Python tests.
Next: verify release, push main, follow checks/native-checks/build-ios,
download and inspect the resulting TIPA. Device startup remains unverified.

CI run 52609026809: Linux checks/sanitizers passed; macOS compilation passed,
but Apple retention test still expected 8 files after capacity changed to 16.
Corrected fixture to create 24 child logs and require exactly 16 retained files,
then re-export and assert the active app marker and session/loss fields survive.
Version incremented to 0.4.7. Rebuild on main required.
