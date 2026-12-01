# Shared Crosshair

**Shared Crosshair** is a lightweight, highly configurable crosshair system for competitive games, with an optional persistent, user-editable profile save system.

Version 1.0.1 — supports Unreal Engine 5.8.

---

## Table of Contents

1. [Quick Start](#quick-start)
2. [Core Concepts](#core-concepts)
3. [Crosshair Profile Reference](#crosshair-profile-reference)
4. [Profile Subsystem API](#profile-subsystem-api)
5. [Crosshair Widget](#crosshair-widget)
6. [Project Settings Reference](#project-settings-reference)
7. [Profile Storage & File Format](#profile-storage--file-format)
8. [Troubleshooting](#troubleshooting)
9. [Version History](#version-history)

---

## Quick Start

### Add the crosshair to your HUD

The crosshair is a single UMG widget: **`CrosshairWidget`**.

1. In your HUD UserWidget (the one you add to the viewport), add a `CrosshairWidget` — from the palette, or as a Blueprint subclass if you want to preset its properties.
2. Center it on screen: place it in an **Overlay** (or Canvas slot) with horizontal and vertical alignment set to **Center**. The widget sizes itself automatically to fit the active profile.
3. Press Play — the crosshair renders immediately using the selected saved profile.

> **Important:** by default the widget automatically renders the profile selected in the profile storage system (see [Core Concepts](#core-concepts)) — any profile values set directly on the widget are replaced at startup. To make the widget render its own editable `CrosshairProfile` values instead, enable `Use Manual Crosshair Profile` on the widget, or disable profile storage entirely in the plugin's project settings.

### Driving dynamic spread (optional)

Enable `Enable Dynamic Lines` and/or `Enable Dynamic Circle` on the profile, then feed the current spread from your weapon or character code — either as a normalized ratio or as a direct pixel amount:

```cpp
// Ratio: 0.0 = rest, 1.0 = full spread, scaled by 'Default Max Dynamic Spread Amount' (project settings)
CrosshairWidget->SetCrosshairCurrentSpreadPercent(0.5f);

// Direct: spread in pixels (before DPI scaling), bypasses the project default — ideal for weapon-specific values
CrosshairWidget->SetCrosshairCurrentSpreadAmount(18.0f);
```

Update it every frame for smooth animation, or only when the value changes — there is no tick requirement, and redundant values are ignored.

### Sway and recoil offset (optional)

Move the whole crosshair without touching layout:

```cpp
CrosshairWidget->SetCrosshairOffset(FVector2D(SwayX, SwayY)); // local UMG translation
```

---

## Core Concepts

The plugin is built around three pieces:

| Piece | Class | Role |
|---|---|---|
| **Profile** | `FCrosshairProfile` | A plain struct holding every visual setting of one crosshair (elements, sizes, colors, rotation, blur). Profiles are what users edit, save, and select. |
| **Profile Subsystem** | `UCrosshairProfileSubsystem` | Game instance subsystem that owns the profile store: loading/saving the JSON file, the list of named profiles, and the **selected profile**. Single source of truth. |
| **Crosshair Widget** | `UCrosshairWidget` | UMG widget that renders a profile as pixel-snapped material layers. Used both as the in-game crosshair and as the live preview in settings menus. Automatically follows the subsystem's selected profile and reacts to profile changes via events. |

**Data flow:** your settings menu edits a `FCrosshairProfile` → calls `SaveProfile` / `CreateProfile` / `SetSelectedProfileName` on the subsystem → the subsystem persists to JSON and broadcasts events → every crosshair widget updates automatically. Your gameplay code never needs to push profiles to the widget manually.

**One widget, two roles.** There is no separate preview class: the in-game crosshair and the settings-menu preview are the same `CrosshairWidget`. For a preview, enable `Use Manual Crosshair Profile` on that instance and push the profile being edited with `SetCrosshairProfile` — the in-game instances stay bound to the subsystem.

**One default, set in Project Settings.** The `Default Profile` project setting is the factory crosshair: the first profile is created from it, and every reset returns to it. Change your game's default crosshair there, not in code.

**Profile storage is optional.** There are two ways to opt out of subsystem-driven rendering:

- **Per widget** — enable `Use Manual Crosshair Profile` on a crosshair widget: it ignores the subsystem entirely and renders the `CrosshairProfile` authored on it (in the details panel or via `SetCrosshairProfile`).
- **Per project** — disable `Enable Profile Storage` in Project Settings: the subsystem is not created at all, and every widget falls back to its own `CrosshairProfile`.

Use these modes when your game manages crosshair settings through its own save system, or when a specific widget (e.g. a menu preview, or a fixed tutorial crosshair) must not follow the player's selected profile.

The subsystem is never created on dedicated servers.

---

## Crosshair Profile Reference

`FCrosshairProfile` is a Blueprint-accessible struct. All fields are readable and writable in Blueprint; values outside the allowed ranges are clamped when a profile is saved, loaded, or applied to a widget.

### General

| Field | Type | Range | Default | Description |
|---|---|---|---|---|
| `ProfileName` | Name | — | `None` | Unique name identifying the profile in the store. See [name rules](#profile-name-rules). |
| `bScaleWithDPI` | bool | — | `false` | Off: render at true pixel size at any resolution. On: scale with the viewport's UI (DPI) scale. |
| `RotationDegrees` | int | 0–360 | 0 | Rotates the whole crosshair. Use 45° on a Standard shape for an X-shape crosshair. |

### Lines

| Field | Type | Range | Default | Description |
|---|---|---|---|---|
| `bEnableLines` | bool | — | `true` | Show the lines element. |
| `LinesShape` | enum | Standard / T-Shape / Y-Shape | Standard | Standard renders 4 lines; T-Shape omits the top line; Y-Shape renders 3 lines in a Y layout. |
| `bEnableDynamicLines` | bool | — | `false` | Line gap expands with the current spread value. |
| `LineLength` | int | 1–50 | 8 | Length of each line in pixels. |
| `LineThickness` | int | 1–20 | 2 | Thickness of each line in pixels. |
| `LineGap` | int | 0–50 | 6 | Distance from center to the start of each line. |
| `LineOutlineThickness` | int | 0–4 | 1 | Outline width; 0 disables the outline. |
| `LineBlur` | float | 0–5 | 0 | Edge softness; 0 is fully crisp. |
| `LineColor` | LinearColor | — | Red | Fill color (alpha supported). |
| `LineOutlineColor` | LinearColor | — | Black | Outline color (alpha supported). |

### Dot

| Field | Type | Range | Default | Description |
|---|---|---|---|---|
| `bEnableDot` | bool | — | `false` | Show the center dot. |
| `DotSize` | int | 1–50 | 4 | Dot size in pixels. |
| `DotOutlineThickness` | int | 0–4 | 1 | Outline width; 0 disables the outline. |
| `DotBlur` | float | 0–5 | 0 | Edge softness; 0 is fully crisp. |
| `DotColor` | LinearColor | — | Red | Fill color (alpha supported). |
| `DotOutlineColor` | LinearColor | — | Black | Outline color (alpha supported). |

### Circle

| Field | Type | Range | Default | Description |
|---|---|---|---|---|
| `bEnableCircle` | bool | — | `false` | Show the circle element. |
| `bEnableDynamicCircle` | bool | — | `false` | Circle radius expands with the current spread value. |
| `CircleRadius` | int | 1–100 | 10 | Radius to the circle centerline, in pixels. |
| `CircleThickness` | int | 1–20 | 2 | Ring thickness in pixels. |
| `CircleOutlineThickness` | int | 0–4 | 1 | Outline width; 0 disables the outline. |
| `CircleBlur` | float | 0–5 | 0 | Edge softness; 0 is fully crisp. |
| `CircleColor` | LinearColor | — | Red | Fill color (alpha supported). |
| `CircleOutlineColor` | LinearColor | — | Black | Outline color (alpha supported). |

### Profile name rules

Leading and trailing spaces are trimmed, then a name is **rejected** (functions return `false`, with a warning in the log) when it:

- is empty,
- is longer than `Max Profile Name Length` (Project Settings, default 10 characters),
- contains anything other than ASCII letters and digits (no spaces, symbols or accented letters),
- is `None` (reserved by Unreal's `FName`).

Names are compared without case: `Sniper1` and `sniper1` are the same profile. Invalid names are never truncated or fixed silently; they fail so your UI can show feedback.

**Validating player input.** Call `ValidateProfileName` while the player types a new name. On top of the rules above, it also rejects:

- the default profile's name (`Default` unless you changed `Default Profile`),
- a name already used by another profile,
- any new name once the store holds `Max Profile Count` profiles.

It returns a short, localizable reason (`OutError`) ready to display under the text field. For a rename, pass the profile's current name as `IgnoredProfileName`. An unchanged name, or one that only changes case, then returns `false` with an empty error, so the confirm button stays disabled without showing an error.

---

## Profile Subsystem API

`UCrosshairProfileSubsystem` is a `UGameInstanceSubsystem` — get it from the Game Instance in Blueprint or C++:

```cpp
UCrosshairProfileSubsystem* Profiles = GetGameInstance()->GetSubsystem<UCrosshairProfileSubsystem>();
```

> When `Enable Profile Storage` is disabled in Project Settings, the subsystem does not exist and this returns `null`.

### Profile management

| Function | Description |
|---|---|
| `SaveProfile(Profile)` | Saves or overwrites a profile under its `ProfileName`, and writes to disk. Fails if the name is invalid or the store is full (`Max Profile Count`). |
| `CreateProfile(Name)` | Creates a profile as a copy of the selected one, then selects it. Fails if the name is invalid, already used, or the store is full. Unlike `SaveProfile`, it never overwrites. |
| `LoadProfile(Name, OutProfile)` | Gets a profile by name from the in-memory store. |
| `HasProfile(Name)` | Whether a profile with this name exists. |
| `ValidateProfileName(Name, IgnoredName, OutError)` | Checks a name typed by the player and returns a short reason when it is refused. See [Validating player input](#profile-name-rules). |
| `DeleteProfile(Name)` | Removes a profile. If it was selected, the first remaining profile (alphabetically) is selected. Deleting the last profile recreates one from `Default Profile`. |
| `RenameProfile(OldName, NewName)` | Renames a profile, keeping its settings and selection state. Fails if `NewName` already exists. |
| `ResetProfileToDefault(Name)` | Resets an existing profile's values to the `Default Profile` project setting, keeping its name. |
| `GetAllProfileNames()` | All profile names, sorted alphabetically. |

### Selection

| Function | Description |
|---|---|
| `SetSelectedProfileName(Name)` | Selects a profile by name (must exist). Persisted with the profiles. |
| `GetSelectedProfileName(OutName)` | The currently selected profile name. |
| `LoadSelectedProfile(OutProfile)` | Gets the currently selected profile. |
| `GetSelectedProfileOrDefault()` | The selected profile, or the `Default Profile` project setting if none can be loaded. Never fails. |
| `ResetSelectedProfileToDefault()` | Resets the selected profile's values to `Default Profile`, keeping its name and the selection. |

### Store management

| Function | Description |
|---|---|
| `InitializeProfiles()` | Loads from disk if needed. If the store is empty, creates and selects a profile from `Default Profile`. Called automatically at startup. |
| `ReloadProfiles()` | Discards in-memory state and reloads from disk. |
| `FlushProfiles()` | Writes the in-memory store to disk. With `Profile Flush Mode` set to **Immediate** (default), mutating functions already flush automatically. With **Deferred**, call this to persist pending changes (e.g. when the player closes the settings menu). |
| `GetProfilesFilePath()` | The resolved absolute path of the JSON storage file. |

All mutating functions return `false` on failure and log a warning to `LogSharedCrosshair`.

### Events

| Event | Fires when |
|---|---|
| `OnProfileSaved(Profile)` | A profile's content was saved, created or reset. After a rename, fires for the new name — unless the renamed profile was the selected one, in which case `OnSelectedProfileChanged` fires instead. |
| `OnProfileDeleted(ProfileName)` | A profile was deleted (also fires for the old name after a rename). |
| `OnSelectedProfileChanged(ProfileName, Profile)` | The selection changed — including when the selected profile is renamed. |

> **Binding contract:** `OnSelectedProfileChanged` fires only when the *selection* changes; edits to the currently selected profile fire `OnProfileSaved`. To track "the crosshair the player should see", bind **both** — this is exactly what `UCrosshairWidget` does internally.
>
> A rename arrives as a pair of events: `OnProfileDeleted` for the old name, then `OnProfileSaved` for the new name (or `OnSelectedProfileChanged` if the renamed profile was selected). UIs that rebuild a profile list should therefore refresh on **all three** events.

---

## Crosshair Widget

`UCrosshairWidget` is a `UUserWidget` that renders the crosshair as three material layers (lines, dot, circle) inside a self-sizing box. It builds its own widget hierarchy — no setup required in the UMG designer.

### Behavior

The profile the widget renders is resolved when it is constructed:

- **Subsystem-driven** (default): the widget applies the subsystem's selected profile and subscribes to `OnSelectedProfileChanged` and `OnProfileSaved`. The crosshair follows the user's choice automatically, including live edits.
- **Manual profile** (`Use Manual Crosshair Profile` enabled): the widget ignores the subsystem entirely — no event bindings — and renders its own `CrosshairProfile` property, editable in the details panel or via `SetCrosshairProfile`. Manual widgets also render their profile in the UMG designer, so you see the crosshair while building your menu.
- **Fallback**: if the subsystem does not exist (profile storage disabled, or dedicated server), the widget behaves as in manual mode and renders its own `CrosshairProfile`.

### API

| Member | Description |
|---|---|
| `SetCrosshairProfile(Profile)` | Sets the profile to render (sanitized on assignment). Note: overwritten by subsystem events unless manual mode is enabled. |
| `GetCrosshairProfile()` | The profile currently being rendered. |
| `SetCrosshairCurrentSpreadPercent(Value)` | Sets the dynamic spread from a 0–1 ratio, converted to pixels using `Default Max Dynamic Spread Amount` from project settings. Only affects elements with dynamic mode enabled. |
| `SetCrosshairCurrentSpreadAmount(Value)` | Sets the dynamic spread as a direct pixel amount (before DPI scaling), bypassing the project default — use for weapon-specific spread values. |
| `SetCrosshairOffset(Offset)` | Applies a local translation to the whole crosshair — intended for weapon sway and recoil. |
| `SetDrawCrosshair(bool)` | Shows or hides the crosshair without changing the active profile (e.g. while aiming down sights, in menus, or spectating). |
| `bUseManualCrosshairProfile` | When enabled, this widget ignores the profile subsystem and renders its own `CrosshairProfile`. Default `false`. |
| `bDrawCrosshair` | Same visibility toggle as a property, editable per-instance. |

### Pixel-perfect rendering

The widget is engineered so the crosshair stays razor-sharp regardless of resolution or UI scale:

- **DPI-compensated layout**: when `bScaleWithDPI` is off (default), the widget divides its layout size by the viewport scale so the material canvas maps 1:1 to physical screen pixels — a 2-pixel line is exactly 2 pixels at 1080p and at 4K, even though the widget lives inside UMG.
- **Parity-aware snapping**: the canvas automatically chooses an odd or even pixel size to match the line thickness, so all elements share a common center that lands exactly on (or exactly between) pixels — no half-covered pixels, no asymmetric gaps.
- **Automatic scale tracking**: resolution and DPI changes are detected and the crosshair re-snaps immediately.

Rotation (`RotationDegrees`) is applied as a render transform around the exact center, so a rotated crosshair stays centered.

### Custom widget tree (advanced)

If you need extra visuals inside the crosshair widget, you can subclass it in UMG and provide your own tree instead of the auto-built one. The widget looks for these exact names: `CrosshairSizeBox` (root SizeBox), `CrosshairOverlay` (Overlay inside it), and three Image widgets: `LinesLayer`, `RingLayer`, `DotLayer`. If any are missing, a warning is logged and the crosshair does not render.

### Performance notes

- Three UMG image layers at most; disabled elements are collapsed.
- Material parameters are recomputed only when the profile, spread value, or viewport scale actually changes — redundant spread updates are ignored, and the per-frame tick only compares the cached viewport scale.
- Calling the spread setters from a tick is fine, but not required — event-driven updates work equally well.

---

## Project Settings Reference

`Project Settings → Plugins → Shared Crosshair` (class `USharedCrosshairSettings`, saved to `DefaultGame.ini`).

### Profiles Storage

| Setting | Default | Description |
|---|---|---|
| `Enable Profile Storage` | `true` | Enables the profile subsystem and JSON persistence. Disable when your game owns crosshair settings itself. **Requires an editor restart to take effect.** |
| `Profile Storage Location` | User Settings Directory | Base directory for the storage file. See [Profile Storage](#profile-storage--file-format). |
| `Relative Profile File Path` | `CrosshairProfiles.json` | File path relative to the base directory. |
| `Max Profile Count` | 32 (1–256) | Maximum number of stored profiles. ⚠ Reducing this below the number of existing saved profiles discards the excess profiles on next load. |
| `Max Profile Name Length` | 10 (1–128) | Maximum profile name length in characters. ⚠ Reducing this discards existing profiles whose names exceed the new limit. |
| `Profile Flush Mode` | Immediate | When profile changes are written to disk. **Immediate**: every change is saved right away — safest against crashes. **Deferred**: changes stay in memory until `FlushProfiles()` is called or the game shuts down — avoids repeated disk writes while a settings menu edits profiles, at the cost of losing unsaved changes if the game crashes before a flush. |

### Default Profile

| Setting | Default | Description |
|---|---|---|
| `Default Profile` | Struct defaults, named `Default` | The factory crosshair, edited like any profile. Used for the profile created when the store is empty, by `ResetProfileToDefault` / `ResetSelectedProfileToDefault`, and by `GetSelectedProfileOrDefault` when nothing can be loaded. Its `ProfileName` names that first profile and is reserved for player-created names. If it is not a valid name, `Default` is used instead. |

### Dynamic Spread

| Setting | Default | Description |
|---|---|---|
| `Default Max Dynamic Spread Amount` | 5 (0–20) | Extra line gap / circle radius in pixels applied at full spread (ratio = 1.0) when using `SetCrosshairCurrentSpreadPercent`. Not used by `SetCrosshairCurrentSpreadAmount`. |

### Materials

Soft references to the three crosshair layer materials (lines, dot, circle). Replace them only if you are substituting your own materials — replacements must expose the same material parameters as the originals.

---

## Profile Storage & File Format

### Location

| `Profile Storage Location` | Resolved path |
|---|---|
| **User Settings Directory** (default) | `<UserSettingsDir>/<ProjectName>/<RelativeProfileFilePath>` — on Windows: `%LOCALAPPDATA%\<ProjectName>\CrosshairProfiles.json`. Per-user, always writable — recommended for shipped games. |
| **Project Saved Directory** | `<Project>/Saved/<RelativeProfileFilePath>`. Convenient during development; may not be writable in installed builds (e.g. under Program Files). |

`GetProfilesFilePath()` on the subsystem returns the resolved path at runtime.

### File format

The file is human-readable JSON:

```jsonc
{
    "FileVersion": 1,
    "Profiles": {
        "Default": { /* profile fields */ },
        "MyDuelProfile": { /* profile fields */ }
    },
    "SelectedProfile": "MyDuelProfile"
}
```

Profile fields mirror `FCrosshairProfile`. The file is safe to edit by hand **while the game is not running** — out-of-range values are clamped on load.

### Persistence behavior

- With `Profile Flush Mode` = **Immediate** (default), every mutating call (`SaveProfile`, `DeleteProfile`, `RenameProfile`, `SetSelectedProfileName`, …) writes to disk immediately. With **Deferred**, mutations only update memory, and the file is written on `FlushProfiles()` or at shutdown — a crash before then loses the unsaved changes.
- Writes are **atomic**: the file is written to a temporary file first, then swapped in — a crash mid-write cannot corrupt existing profiles.
- `FileVersion` allows future format migrations. Files written by a *newer* plugin version are not loaded.
- **Invalid files are reset**: if the file cannot be read, is not valid JSON, or has a newer `FileVersion`, it is replaced by a single profile made from `Default Profile` (logged as a warning). Individual profiles that fail to parse, violate the name rules, or exceed the configured limits are skipped with a warning and dropped from the file on the next save.
- If the store is empty, a profile is created from `Default Profile` and selected automatically.

---

## Troubleshooting

All plugin warnings and errors are logged to the **`LogSharedCrosshair`** category — check the Output Log first.

**The crosshair does not render in a packaged build (but works in PIE).**
The crosshair materials were not included in the cook. The log will show `CrosshairWidget failed to load ... material`. This does not happen in normal configurations (the materials are pulled in through the plugin settings), but strict packaging setups can exclude them. Fix by adding the plugin's material folder to `DefaultGame.ini`:

```ini
[/Script/UnrealEd.ProjectPackagingSettings]
+DirectoriesToAlwaysCook=(Path="/SharedCrosshair/SharedCrosshair/Materials")
```

The same applies if you replaced the default materials with your own — ensure they are referenced by cooked content or listed here.

**My saved profiles were reset to a single default profile.**
The storage file was unreadable or contained invalid JSON, and the plugin reset it (see [Persistence behavior](#persistence-behavior)). The log states the exact reason. Common causes: hand-editing the file while breaking its JSON syntax, or another program locking the file.

**Values I set on the widget's `CrosshairProfile` are ignored.**
Profile storage is enabled, so the widget applies the subsystem's selected profile at startup, replacing authored values. Either edit profiles through the subsystem, enable `Use Manual Crosshair Profile` on the widget, or disable `Enable Profile Storage` project-wide to make the widget's own profile authoritative.

**`SaveProfile` / `CreateProfile` / `RenameProfile` returns false.**
The profile name violates the [name rules](#profile-name-rules), the name is already used (`CreateProfile`, `RenameProfile`), or the store is at `Max Profile Count`. The log states which. Validate names with `ValidateProfileName` first to show the reason to the player.

**The profile subsystem is null.**
`Enable Profile Storage` is disabled (the subsystem is not created), or you are on a dedicated server. Note that changing `Enable Profile Storage` requires an editor restart.

**The crosshair is not centered on screen.**
The widget sizes itself but does not position itself — its slot in your HUD layout must be centered (Overlay or Canvas slot with Center/Center alignment).

**A custom widget tree renders nothing.**
Your subclassed widget tree is missing one of the required named widgets (`CrosshairSizeBox`, `CrosshairOverlay`, `LinesLayer`, `RingLayer`, `DotLayer`) — the log warns when this happens. See [Custom widget tree](#custom-widget-tree-advanced).

---

## Version History

Current version: **1.0.1**. See [CHANGELOG.md](../CHANGELOG.md) for the changes in each release, including how to upgrade from 1.0.
