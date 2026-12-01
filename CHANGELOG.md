# Changelog

All notable changes to **Shared Crosshair** are listed here, newest first.

## [1.0.1]

### Upgrading from 1.0

Profile names are stricter in 1.0.1. When profiles load, any saved profile whose name breaks the new rules is skipped with a warning in `LogSharedCrosshair`, and the next save removes it from the file. This affects names that:

- contain spaces, symbols or accented letters, or
- are 11 to 16 characters long. The default `Max Profile Name Length` dropped from 16 to 10.

To keep longer names, set `Max Profile Name Length` back to 16 in `Project Settings → Plugins → Shared Crosshair` before players update. Names with other characters cannot be kept.

### Added

- `CreateProfile(Name)`: creates a profile as a copy of the selected one and selects it. Unlike `SaveProfile`, it never overwrites an existing profile.
- `ValidateProfileName(Name, IgnoredName, OutError)`: checks a name typed by the player and returns a short, localizable reason to show in the UI. It also rejects the default profile's name, names already used, and new names once `Max Profile Count` is reached. Pass the current name as `IgnoredName` when renaming.
- `Default Profile` project setting: the factory crosshair, edited like any profile. It is used for the profile created when the store is empty, for resets, and by `GetSelectedProfileOrDefault`. Its `ProfileName` (`Default`) names that first profile.

### Changed

- Profile names accept ASCII letters and digits only, and default to 10 characters max (was 16).
- `ResetSelectedProfileToDefault` resets the selected profile's values to `Default Profile`, keeping its name. It used to select the `Default` profile instead, creating it if needed.
- `ResetProfileToDefault` and `GetSelectedProfileOrDefault` use the `Default Profile` project setting instead of the built-in struct defaults.
- Deleting the selected profile now selects the first remaining profile alphabetically, instead of selecting or recreating `Default`. A profile is recreated from `Default Profile` only when the last one is deleted.
- Publisher name updated to Nicolas Pauchet in the source files and plugin descriptor.

### Removed

- Demo content (`Content/SharedCrosshair/Demo`): the demo map, crosshair settings menu, demo HUD, GameMode, PlayerController and display set.

### Fixed

- README: the packaging fix in Troubleshooting gave a wrong material path. The correct path is `/SharedCrosshair/SharedCrosshair/Materials`.
## [1.0]

Initial release.

- Lines (standard / T-shape / Y-shape), dot and circle elements, with outlines, per-element colors and per-element blur.
- Free crosshair rotation (0–360°).
- Pixel-perfect UMG rendering with DPI-compensated layout, parity-aware snapping and optional DPI scaling.
- Dynamic spread for lines and circle, driven as a 0–1 ratio or a direct pixel amount.
- Crosshair offset API for weapon sway and recoil.
- JSON profile storage with atomic writes, versioning and selection persistence.
- Profile subsystem with a Blueprint API and change events.
- A single `CrosshairWidget` for both in-game rendering and settings-menu preview.
- Project settings: storage configuration, profile limits, dynamic spread amplitude, material overrides.
- Demo map with a full-featured crosshair settings menu.
