# Changelog

All notable changes to **Shared Crosshair** are listed here, newest first.

## [1.0.1]

- **Added `CreateProfile(Name)`:** Creates and selects a copy of the active profile without overwriting existing ones.
- **Added `ValidateProfileName(Name, IgnoredName, OutError)`:** Validates player input against ASCII/length rules, duplicates, the default name, and `Max Profile Count`. Pass the current name to `IgnoredName` when renaming.
- **Added `Default Profile` project setting:** Replaces built-in struct defaults for initial profile creation, resets, and `GetSelectedProfileOrDefault`.
- **Changed profile name rules:** Restricted to ASCII letters and digits with a 10-character default limit (down from 16).
- **Changed profile reset & delete behavior:** `ResetSelectedProfileToDefault` now keeps the active profile's name instead of switching to `Default`. Deleting the active profile selects the first remaining profile alphabetically (recreating `Default` only if none remain).
- **Updated publisher metadata:** Set publisher name to Nicolas Pauchet in source files and `.uplugin`.
- **Removed demo content:** Stripped `Content/SharedCrosshair/Demo` (demo map, menu, HUD, GameMode, PlayerController, and display set).
- **Fixed README troubleshooting path:** Corrected the material path to `/SharedCrosshair/SharedCrosshair/Materials`.

## [1.0]

Initial release.
