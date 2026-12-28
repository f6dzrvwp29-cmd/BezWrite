# BezWrite 0.4.2 (9): icon and Telegram

- The supplied 1024×1024 RGB PNG is used unchanged for the application icon
  and the loader header. iOS generates device icon renditions from AppIcon.
- Original PNG SHA-256:
  968b0fa6a8261f25d14229ee6f06327248a256c6b0a553189394aa6bdb2708b6.
- The UIKit header loads LoaderIcon from the compiled asset catalog.
- The loader Telegram button displays @BezWrite and opens https://t.me/BezWrite.
- The bundle identifier is preserved. The marketing version remains 0.4.2;
  the build number is 9 to distinguish the updated package.

Portable make verify passes. The iOS workflow also checks the compiled asset
catalog and the AppIcon entry in the built Info.plist before uploading IPA/TIPA.
