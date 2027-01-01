# PrizmGBC

<p align="center"><img src="PrizmGBC-logo.svg" alt="PrizmGBC logo" width="420"></p>
<p align="center"><strong>A Game Boy and Game Boy Color emulator for the Casio fx-CG50.</strong><br>Built for the calculator and distributed as a native <code>.g3a</code> add-in.</p>
<p align="center"><a href="https://github.com/Jzx12348/PrizmGBC/releases/latest"><strong>Latest stable release: v1.5.0</strong></a> · <a href="https://jzx12348.github.io/PrizmGBC/">Project website</a> · <a href="https://github.com/Jzx12348/PrizmGBC/releases">All releases</a></p>

---

## Overview

PrizmGBC is a community-developed fork of [Prizoop](https://github.com/tswilliamson/prizoop), bringing classic handheld gaming to Casio Prizm graphing calculators.

The project is primarily developed for the **Casio fx-CG50**. Compatibility and performance can vary between games, calculator models and OS versions. The current stable release is v1.5.0, published December 8, 2026. Project status and development documentation were reviewed on January 1, 2027.

## Core emulator features

- **Game Boy and Game Boy Color support** for .gb and .gbc ROMs, plus inherited .gbz support.
- **Redesigned game library** with persistent grid/list layouts and improved navigation.
- **Favourites, recently played and playtime tracking** for individual games.
- **Game information pages** showing ROM title, file size, cartridge type and memory capacities.
- **Per-game settings profiles** for performance, display, audio and controls.
- **Three manual save-state slots**, with F3 save and F4 load shortcuts.
- **Function-key shortcuts**: F1 returns to the library from other menus, F2 Settings, F3 Favourite, F4 List/Grid, F5 Notes and F6 Play. In v1.4.0, F1 also launches the last played game directly from the library.
- **Categorised settings** for Performance, Display, Controls, Audio and System, with improved tab spacing.
- **Configurable key mappings** and display modes including native 1×, 1.5× Fit and 2× Crop.
- **Native calculator installation** through a .g3a add-in.


## v1.5.0 release · Game Library Evolution

v1.5.0 expands the library without moving or modifying ROM files:

- **Custom collections:** Create, rename and delete up to eight collections, assign games to multiple collections, and see live member counts.
- **Collection-safe organisation:** Membership is stored separately from ROMs and save data. Removing a collection removes only its metadata.
- **Enhanced search:** Search filenames and readable internal Game Boy titles, including preserved headers in supported GBZ containers.
- **Combined filtering:** Use search alongside built-in library filters and an active custom collection.
- **Richer Game Information:** View internal title, filename, format, file size, mapper, ROM/RAM capacity, header checksum, playtime and collection memberships.
- **Versioned library storage:** CRC-checked PGCL data with alternating recovery slots, bounded capacity and safe handling of missing, truncated or invalid metadata.

The stable v1.5.0 release has completed its automated build and regression checks. User testing has reported no known outstanding bugs. See the [v1.5.0 release notes](RELEASE_NOTES_v1.5.0.md), [testing guide](TESTING.md) and [GitHub Actions](https://github.com/Jzx12348/PrizmGBC/actions) for project validation details.

## v1.6.0 development · Save-State Management

The active development build expands the save-state manager while keeping the three manual slots and Quick Resume separate:

- Transactional manual and Quick Resume writes with read-back verification and recovery copies.
- PGSB v1 portable backup files with ROM identity, payload length and CRC-32 validation.
- Up to eight named backups per game, persisted in a recoverable PGBI catalogue.
- Backup browser with per-file VALID, MISSING and INVALID checks when a game is loaded, plus recorded local creation time and file size.
- Create backups with custom names, rename or delete them, restore safely to the selected manual slot, and view free storage.
- Import and export through calculator storage root files: copy a compatible backup to `PRIZMIMP.PGS` to import; export writes `PRIZMEXP.PGS`.

The development build is experimental. Custom backup naming is now available when creating a backup from a manual slot. Physical fx-CG50 testing, interruption testing and compatibility checks remain outstanding. See the [v1.6.0 roadmap](docs/ROADMAP_v1.6.0.md) and [testing checklist](TESTING.md).

## v1.3.2 patch

- **F5 NOTES safety:** Hardened notes-file loading and rendering with validated offsets, a null-terminated read buffer and bounds-checked line rendering.

## v1.5.0 release highlights

- Custom collections with create, rename, delete, assignment and live member counts.
- Multi-collection membership without moving or renaming ROM files.
- ALPHA search across ROM filenames and readable internal Game Boy titles.
- Search combined with built-in filters and custom collections.
- Versioned PGCL library storage with CRC-32 validation, generation tracking and alternating recovery files.
- Expanded Game Information with collection memberships and cartridge metadata.
- Preserved original ROM headers in GBZ containers for reliable title and cartridge metadata.

## v1.4.0 release highlights

- Four interface themes: Graphite, OLED, Classic and Paper, with independently configurable Mint, Cyan, Gold or Amber accents.
- Quick Resume with a dedicated per-game automatic state file, separate from the three manual save slots.
- F1 Quick Launch for the most recently played game.
- Redesigned game information with cartridge details, playtime and ROM header-checksum status. Compressed `.gbz` containers retain the original 0x180-byte ROM header at the start, so title and cartridge metadata remain readable without parsing compressed page data as a header.
- Six persistent library filters: All, Favourites, Recently Played, Unplayed, Game Boy Color and Compressed.
- Seven library sort modes: Name A–Z, Recent, Favourites, Most Played, Name Z–A, Least Played and Unplayed First.
- Control remapping swaps an existing duplicate physical-key binding automatically. Per-game profiles preserve custom key maps.
- Selectable performance display: Off, compact FPS-only counter or full FPS + frame-skip overlay. The FPS sample is updated every 30 frames, and display text is reformatted only when its values change.
- Visible-row library rendering optimisation.
- Per-slot save-state previews: each manual slot stores its own 80 × 72 thumbnail and captured colour palette in a separate companion file. The latest complete gameplay frame is captured for in-game F3 saves as well as MENU exits. Quick Resume remains separate.
- Redesigned the Settings layout with clearer category tabs and a two-column System page for all eight options. Theme and accent changes are saved immediately.
- Faster return from gameplay: reuse the in-memory ROM library, skip unnecessary sorting and redundant full-screen redraws, and reduce save-state flash writes with a reusable staging buffer and bounded 16 KB chunks.
- Reworked the main library's selected-game side panel with width-aware text fitting, shorter status labels and clear separators. Long filenames and detail-screen metadata are truncated safely instead of colliding with adjacent content.
- F5 Notes paging/path fixes and ROM search-handle cleanup. The earlier launcher regression appears resolved in physical testing and remains in the regression checklist.

The Performance Display setting is available under Settings → System. `FS` means frame skip: `FS:AUTO` indicates automatic frame skipping, while `FS:n` reports the configured fixed frame-skip value. The v1.4.0 stable release also includes persistent per-slot save-state thumbnails and four complete interface themes.

## v1.3.1 patch

- Added **F1 MENU** and **F5 NOTES** hints to the game-library footer, alongside the existing F2, F3, F4 and F6 actions.
- F5 opens the selected game's matching notes file from the menu; its in-game Select mapping is unchanged.
- **fx-CG50 stability patch:** Removed Ptune2 calls on CG50 devices and hardened shutdown cleanup. The later F5-related launcher regression was addressed by additional v1.4.0 fixes.

## Download and install

1. Open the [latest stable release](https://github.com/Jzx12348/PrizmGBC/releases/latest).
2. Download **PrizmGBC.g3a**.
3. Connect the fx-CG50 to your computer and open its storage.
4. Copy the add-in to the calculator's root directory.
5. Copy your legally obtained .gb, .gbc or supported .gbz ROM files to the calculator.
6. Safely eject the calculator and launch **PrizmGBC** from the add-in menu.

Use short, simple ROM filenames. The original Prizoop documentation recommends names shorter than 12 characters; whether that limitation can be relaxed has not been verified for this fork.

## Controls

The default mappings are listed below. They can be changed in the in-emulator Controls settings.

| Game Boy control | Default calculator key |
| --- | --- |
| Directional pad | Calculator directional pad |
| A | SHIFT |
| B | OPTN |
| Select | F5 |
| Start | F6 |
| Save state | F3 |
| Load state | F4 |
| Increase volume | + |
| Decrease volume | - |

In v1.5.0, **F1** launches the most recently played game from the library and restores its dedicated Quick Resume state when available. From other menus, **F1** returns to the library. **F5** opens the selected game's matching `.txt` notes file; during gameplay, **F5** retains its Game Boy Select mapping.

The **MENU** key exits the current game to the emulator menu. Press MENU again to return to the calculator's main system.

## Building from source

PrizmGBC uses the **PrizmSDK / FXCGSDK toolchain**. It is not a standard desktop C++ project and cannot be built with a regular host compiler.

### Requirements

- A compatible PrizmSDK installation.
- The SDK compiler, libraries, make rules and mkg3a utility.
- A Windows or Linux environment configured for the SDK toolchain.

### SDK directory layout

The default Makefile lookup expects the repository at PrizmSDK/projects/PrizmGBC:

    PrizmSDK/
    ├── bin/
    ├── toolchain/
    └── projects/
        └── PrizmGBC/
            ├── Makefile
            ├── make-DeviceRelease.bat
            └── src/

If the SDK is installed elsewhere, set the FXCGSDK environment variable to the absolute path of the SDK root.

### Windows

From a command prompt in the repository root, run:

    make-DeviceRelease.bat

A successful device-release build should produce PrizmGBC.g3a.

### Linux

With a Linux-compatible SDK installation, run:

    export FXCGSDK="/absolute/path/to/PrizmSDK"
    make clean
    make DEFINES="-DTARGET_PRIZM=1 -DDEBUG=0" CONFIG=DeviceRelease

The exact toolchain and SDK components must match the Makefile's expectations. A successful compile does not by itself prove that the add-in works on a physical calculator.

### Visual Studio project

The optional Visual Studio solution is located at <code>proj/PrizmGBC.sln</code>. It contains the calculator project and the separate <code>comp-gb</code> ROM compression utility. The compressor is a standalone Windows command-line tool that creates emulator-compatible <code>.gbz</code> files from <code>.gb</code> and <code>.gbc</code> ROMs. It uses the separately licensed ZX7 implementation included under <code>comp-gb/zx7/</code>; its copyright and BSD 3-Clause terms are preserved in that directory. Build the <code>comp-gb</code> project in Visual Studio, then run <code>comp-gb.exe game.gb</code> or drag a ROM file onto the executable. The output is written beside the source ROM with a <code>.gbz</code> extension. The utility is optional and is not required to build or run the emulator. The primary supported calculator release build remains the PrizmSDK Makefile workflow used by GitHub Actions.

### If the build fails

Check that:

- The repository is in PrizmSDK/projects/PrizmGBC, or FXCGSDK points to the SDK root.
- PrizmSDK/bin/make.exe exists on Windows.
- PrizmSDK/toolchain/prizm_rules exists.
- The SDK compiler and libraries are installed.
- The build is being run from the repository root.

To clean generated output before rebuilding, run rebuild.bat followed by make-DeviceRelease.bat on Windows. Do not remove source files or SDK directories.

## Project structure

| Path | Purpose |
| --- | --- |
| <code>src/</code> | Emulator core, calculator interface, graphics, audio and menus |
| <code>src/asm/</code> | SH-family assembly routines used by the calculator build |
| <code>src/bg_compressed.cpp</code> | Embedded compressed display backgrounds |
| <code>proj/PrizmGBC.sln</code> | Optional Visual Studio solution |
| <code>comp-gb/</code> | Standalone .gbz compressor and its ZX7 dependency/license |
| <code>tests/</code> | Host-side library metadata storage regression suite with a fake Bfile layer |
| <code>assets/upstream-backgrounds/</code> | Archived source bitmaps; not required by the current build |
| <code>docs/legacy-performance-notes.txt</code> | Archived historical development notes |
| <code>Makefile</code> | PrizmSDK build rules and .g3a packaging |
| <code>make-DeviceRelease.bat</code> | Windows device-release build entry point |

Generated executables and build outputs are intentionally excluded from source control. Build them locally with the relevant toolchain.

## Roadmap

The roadmap describes the current direction of the project. Planned features are targets, not guarantees; implementation may change based on fx-CG50 hardware, memory and SDK limitations.

### v1.3.0 · Library and usability

Released. Includes game information pages, persistent grid/list layout, refined grid navigation, favourites and recently played, playtime display and sorting, manually saved and applied per-game settings profiles, and a dedicated three-slot save-state manager. Settings migration updates legacy default save/load bindings individually while preserving custom mappings.

### v1.4.0 · Personalisation

Released November 29, 2026. The stable release contains the completed feature set listed below, alongside stability fixes carried forward from v1.3.2 testing.

**Included in the stable v1.4.0 release**
- Four interface accent colours: Mint, Cyan, Gold and Amber.
- Quick Resume with a dedicated per-game autosave, separate from the three manual save slots.
- F1 Quick Launch for the most recently played game.
- Redesigned game information screen with a game identity card, cartridge mapper and memory details, playtime and ROM header-checksum status.
- Six persistent library filters: All, Favourites, Recently Played, Unplayed, Game Boy Color and Compressed.
- Seven library sort modes: Name A–Z, Recent, Favourites, Most Played, Name Z–A, Least Played and Unplayed First.
- Configurable game controls with duplicate-key swapping; per-game profiles preserve custom key maps.
- Selectable Performance Display: Off, FPS-only or full FPS + frame-skip overlay, with conditional sampling and cached text formatting.
- Visible-row library rendering optimisation.
- Reworked selected-game side panel and width-aware text fitting across list, grid, filter labels and game information.
- F5 Notes paging/path fixes and ROM search-handle cleanup. The earlier launcher regression appears resolved in physical testing and remains in the regression checklist.

**v1.4.0 release status**
Published as the stable release on November 29, 2026. The release includes the completed feature set described above and a Windows `.gbz` compressor with a separately licensed ZX7 dependency.

### v1.5.0 · Game Library Evolution

Released December 8, 2026. v1.5.0 expands the library without moving or modifying ROM files.

**Included in stable v1.5.0**
- **Custom collections:** Create, rename and delete up to eight collections, assign games to multiple collections, and see live member counts.
- **Collection-safe organisation:** Membership is stored separately from ROMs and save data. Removing a collection removes only its metadata.
- **Enhanced search:** Search filenames and readable internal Game Boy titles, including preserved headers in supported GBZ containers.
- **Combined filtering:** Use search alongside built-in library filters and an active custom collection.
- **Richer game details:** View internal title, filename, format, file size, mapper, ROM/RAM capacity, header checksum, playtime and collection memberships.
- **Versioned library data:** CRC-checked PGCL storage with alternating recovery slots, bounded capacity and safe handling of missing, truncated or invalid metadata.

**Release validation**
- Windows SDK build completed successfully.
- Library metadata regression tests passed, including corruption, partial-write and generation-wrap cases.
- GBZ compressor build and smoke tests passed.
- User testing has reported no known outstanding bugs.

See the [v1.5.0 release notes](RELEASE_NOTES_v1.5.0.md), [testing guide](TESTING.md) and [release workflow](https://github.com/Jzx12348/PrizmGBC/actions/workflows/release.yml).

**Storage capacity:** up to 8 collections, 64 game-membership records and 16-character ASCII collection names. ROM filenames remain within the existing 31-character library limit.

### v1.6.0 · Save-State Management (in development)

**Implemented first:** manual slots and Quick Resume now use temporary-file writes with read-back verification and retain a previous valid state as a recovery copy. The loader can fall back to that copy if the primary file is missing, truncated or belongs to another ROM. The Save State Manager identifies slots with a recovery copy. A portable PGSB v1 backup-container format is also in place, with ROM identity, payload length, header and payload CRC-32 validation. Its host-side regression tests pass in CI and cover CRC-32, corrupt, truncated, unsupported and mismatched data. Physical calculator validation remains outstanding.

**Calculator integration implemented in the development build:** the PGBI catalogue persists on calculator storage with verified temporary-file writes and a recovery companion. The Save State Manager supports creating backups with user-defined names, browsing and validating them, renaming or deleting them, importing and exporting portable files, and restoring a selected backup. Up to eight named backups are supported per game. Duplicate names are rejected. Restore preserves the previous valid manual slot as a recovery copy, and the manager reports available storage. New backups record the calculator's local time-of-day (`HH:MM`) where available, without claiming a calendar date. Corrupt backup primaries can fall back to validated `.old` copies, export replacement is rollback-safe, and import avoids existing or orphaned destination files. Physical fx-CG50 validation, interruption testing and import/export round trips remain outstanding. See the [v1.6.0 development roadmap](docs/ROADMAP_v1.6.0.md) for scope and acceptance criteria.

### v1.7.0 · Emulator Performance

- CPU optimisation.
- Graphics rendering improvements.
- Memory optimisation.
- Better frame pacing.

### v1.8.0 · Audio & Display

- Improved audio options.
- Display configuration.
- More scaling options.
- Visual rendering improvements.

### v1.9.0 · Polish & Preparation

- Interface refinements.
- Compatibility improvements.
- Stability fixes.
- Performance tuning.
- Preparation for v2.0.0.

### v2.0.0 · Major overhaul

A substantial evolution of the emulator and the overall user experience.

- **Emulator engine:** performance optimisation, improved Game Boy and Game Boy Color compatibility, more accurate CPU, graphics, memory and timing behaviour, and audio improvements.
- **Interface:** a complete application UI overhaul, redesigned library, game information pages, updated settings and in-game menus, and transitions where performance permits.
- **Game management:** artwork and metadata, per-game configuration, expanded save-state management and previews where practical, and improved ROM organisation.
- **Configuration:** expanded display and audio options, advanced key mapping, performance monitoring and diagnostics.
- **Personalisation:** themes, accent colours and configurable interface options.
- **Reliability:** broader compatibility testing, better error handling, settings and save migration, and improved stability and memory management.

The v1.6.0 roadmap is tracked in [`docs/ROADMAP_v1.6.0.md`](docs/ROADMAP_v1.6.0.md). The v2.0.0 scope will be refined as earlier releases establish what is practical on the fx-CG50. The existing PrizmGBC logo and application icon are staying unchanged.

## Community and contributing

PrizmGBC is open to community bug reports, feature ideas, compatibility testing and code contributions.

- **[Report a bug](https://github.com/Jzx12348/PrizmGBC/issues/new?template=bug_report.yml):** use the structured form to provide reproducible details.
- **[Request a feature](https://github.com/Jzx12348/PrizmGBC/issues/new?template=feature_request.yml):** share ideas and explain the problem they solve.
- **[Submit a game compatibility report](https://github.com/Jzx12348/PrizmGBC/issues/new?template=compatibility_report.yml):** record how a game performs on a specific build and calculator.
- **[Contribution guide](CONTRIBUTING.md):** learn how to propose code, documentation and testing changes.
- **[Compatibility tracker](COMPATIBILITY.md):** review community game test results.
- **[v1.6.0 development pre-release](https://github.com/Jzx12348/PrizmGBC/releases/tag/v1.6.0-development):** download the current experimental calculator build. Stable users should remain on v1.5.0.
- **[Development testing programme](TESTING.md):** follow the test checklist and submit feedback.
- **[Changelog](CHANGELOG.md):** follow user-facing changes across releases.

Development builds are experimental and are not stable releases. A successful CI build does not guarantee correct operation on a physical calculator. Never upload or distribute copyrighted ROMs or private calculator data.

## ROM files

| File extension | Description |
| --- | --- |
| .gb | Game Boy ROM |
| .gbc | Game Boy Color ROM |
| .gbz | Optional compressed format inherited from Prizoop |
| .txt | Optional game FAQ / notes file |

A FAQ file should use the same base filename as its ROM. For example, Pokemon.gbc can have a matching Pokemon.txt. The inherited FAQ reader expects ANSI text; UTF-8 support has not been established.

A standalone Windows utility for creating `.gbz` files from `.gb` and `.gbc` ROMs is included in `comp-gb/`. See [`comp-gb/README.md`](comp-gb/README.md) for usage and build instructions. The compressor uses the separately licensed ZX7 implementation included with its BSD 3-Clause notice.

Only use game files you are legally entitled to use. Commercial game ROMs are not distributed with PrizmGBC.

## Troubleshooting

### PrizmGBC does not appear in the add-in menu

- Confirm that PrizmGBC.g3a is in the calculator's root directory.
- Check that the file transfer completed and safely eject the calculator.
- Make sure you copied a device-release add-in, not a simulator executable.

### The add-in appears but will not start

Rebuild with a compatible PrizmSDK toolchain and the device-release configuration. Record the exact OS error or startup behaviour before changing emulator code.

### A game starts but does not display correctly

Try a known-good, unmodified .gb or .gbc file. Record whether the issue is a black screen, freeze, incorrect graphics, missing audio or a crash. These symptoms can have different causes.

### The build produces an unexpected filename

The Makefile fixes the target name to PrizmGBC. Build from the repository root and check the generated output before installing it.

## Credits and licensing

PrizmGBC is based on [Prizoop by tswilliamson](https://github.com/tswilliamson/prizoop), which acknowledges [Cinoop by CTurt](https://github.com/CTurt/Cinoop). The upstream project also credits BGB for its usefulness during emulator debugging and compatibility work.

Preserve the original license and copyright notices when modifying or redistributing the project. PrizmGBC does not currently declare a blanket project licence. Check the upstream Prizoop and Cinoop rights, and the terms of each bundled component, before redistributing derivative work. The ZX7 utility's BSD 3-Clause notice is included separately in `comp-gb/zx7/LICENSE.txt`.

## Disclaimer

PrizmGBC is an independent community project. It is not affiliated with, endorsed by or sponsored by CASIO or Nintendo. Game Boy is a Nintendo trademark. Casio and fx-CG50 are trademarks of CASIO COMPUTER CO., LTD.

---

**Project links:** [Website](https://jzx12348.github.io/PrizmGBC/) · [Source code](https://github.com/Jzx12348/PrizmGBC) · [Releases](https://github.com/Jzx12348/PrizmGBC/releases) · [Report an issue](https://github.com/Jzx12348/PrizmGBC/issues)
