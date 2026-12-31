# Repository workflow

Work directly on `main`; do not create feature branches for this project.
After a set of fixes, increment CFBundleShortVersionString and CFBundleVersion
in ios/Info.plist and update the README version badge.
Version rollover rule (base-10 carry): when patch reaches 10 (x.y.10), reset patch to 0 and increment minor (x.(y+1).0); when minor reaches 10 (x.10.0), reset minor to 0 and increment major ((x+1).0.0).
For substantial changes, run verification, push main and follow the GitHub Actions
TIPA build through completion. Inspect failures and fix them on main.
Do not claim device behavior from compilation or archive verification alone.
Regenerate SHA256SUMS after source changes and run make -j4 verify before push.
