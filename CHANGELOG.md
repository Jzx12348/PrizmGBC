# Changelog

## v1.6.0 development · Backup Manager

- Added file-level PGSB validation in the backup browser, including missing, invalid and valid states.
- Added backup rename with a bounded name editor and a recoverable temporary-file replacement.
- Added backup deletion that updates the PGBI catalogue and removes only the selected backup file.
- Added protected restore to the selected manual slot. The backup is validated first, the new state is staged and verified, the previous valid primary state is retained as recovery, and the old slot thumbnail is invalidated.
- Added portable import from `PRIZMIMP.PGS` and export to `PRIZMEXP.PGS` in calculator storage root. Import rejects incompatible ROM identities and invalid containers.
- Added free-storage reporting and a preflight capacity check before large temporary writes.
- Added recovery for an interrupted backup rename by restoring the preserved `.old` file when the active filename is missing.
- Physical fx-CG50 validation and power-loss testing remain outstanding.

## Maintenance update · 2027-01-01

- Added user-defined names when creating a named save backup from the manual-slot view. Duplicate names are rejected before the backup is written.
- Reused the on-calculator name editor for both backup creation and rename, with distinct screen titles.
- Updated the project website copyright year to 2027 and refreshed development documentation to distinguish implemented source from hardware-verified behaviour.

## Website update · 2026-12-08

- Refined the website typography around a Neue Helvetica 75 Bold-inspired campaign treatment: lowercase display headings, tighter tracking and a restrained Helvetica Neue/Helvetica/Arial fallback stack. The proprietary Neue Helvetica font is used when installed and is not redistributed.

All notable user-facing changes to PrizmGBC are documented here. New development changes should be recorded under **Unreleased** as they are merged. When a version is published, move the relevant entries into a dated version section and keep the GitHub release notes consistent.

## Unreleased · v1.6.0 development

- **Transactional save writes:** manual slots and Quick Resume now write to a temporary file and verify its size and ROM identity before replacing the active state.
- **Recovery copies:** the previous valid state is retained as a `.bak` file; loading checks this copy when the primary is missing, truncated or belongs to another ROM. An invalid primary is quarantined as `.bad` when no verified recovery copy is available, rather than being silently discarded.
- **Save State Manager:** slots with a recovery copy are visibly marked.
- **Portable backup format foundation:** added PGSB v1 headers with ROM identity, payload length, header CRC-32 and payload CRC-32 validation.
- **Backup parser tests:** added host-side coverage for corruption, truncation, unsupported versions, wrong-ROM/checksum files, invalid names and payload limits.
- **Calculator-side backup catalogue:** PGBI catalogues now persist on calculator storage through verified temporary-file writes with a recovery companion.
- **Named backup creation:** F2 in the Save State Manager opens an on-calculator name editor and creates a PGSB backup from the selected manual slot. Duplicate names are rejected. The written file is verified before the catalogue is committed, and a valid recovery copy can be used when the primary state is unavailable. Up to eight backups are supported per game.
- Physical fx-CG50 validation, interruption testing, import/export round trips and restore rollback tests remain outstanding. See [docs/ROADMAP_v1.6.0.md](docs/ROADMAP_v1.6.0.md).

## v1.5.0 - 2026-12-08

- **Game Library Evolution:** Added up to eight custom collections with create, rename, delete, assignment and live member counts.
- **Multi-collection membership:** Games can belong to multiple collections without moving or renaming ROM files.
- **Library search:** Added ALPHA search across ROM filenames and readable internal Game Boy titles. Search combines with built-in filters and custom collections.
- **Versioned library storage:** Added PGCL data with versioning, generation tracking, CRC-32 validation and alternating recovery files.
- **Storage hardening:** Improved handling of partial writes, corrupted or truncated data, unsupported versions, invalid membership records and 32-bit generation-counter wrap-around.
- **GBZ metadata:** Preserved the original 0x180-byte ROM header in compressed containers so title and cartridge metadata remain accessible.
- **Game Information:** Added collection memberships alongside filename, format, mapper, ROM/RAM capacity, file size, playtime and header-checksum information.
- **Library polish:** Added active-collection and search indicators, live collection counts and improved selection preservation across filters.
- **Regression coverage:** Expanded host-side tests for collection operations, multi-membership, dual-slot recovery, write failures, malformed data and capacity limits.
- **Validation:** Windows SDK build, library metadata regression tests and GBZ compressor smoke tests are part of the release workflow. User testing has reported no known outstanding bugs.

## v1.4.0 - 2026-11-29

- Added four configurable interface accent colours: Mint, Cyan, Gold and Amber. Expanded persistent library filters to All, Favourites, Recently Played, Unplayed, Game Boy Color and Compressed. These preferences reuse reserved settings bytes without changing the settings record size.
- Added four complete interface themes: Graphite, OLED, Classic and Paper. Theme colours cover the menu canvas, headers, panels, cards, borders, primary and secondary text, and warning states; the four accent colours remain independently configurable. The theme preference uses a previously reserved settings byte, with the v1.4.0 settings-version-15 upgrade defaulting existing installations to Graphite while preserving their other preferences.
- Added Quick Resume with a dedicated per-game automatic state file. It restores gameplay on the next launch and does not overwrite the three manual save-state slots.
- Added F1 Quick Launch for the most recently played game.
- Redesigned the game information screen with a clearer game identity header, cartridge mapper and memory details, playtime, and ROM header-checksum status. Compressed `.gbz` containers retain the original 0x180-byte ROM header at the start, so title and cartridge metadata remain readable without parsing compressed page data as a header.
- Expanded library organisation with six filters (All, Favourites, Recent, Unplayed, Game Boy Color and Compressed) and seven sort modes (Name A–Z/Z–A, Recent, Favourites, Most Played, Least Played and Unplayed First).
- Improved control remapping: assigning an already-used physical key swaps the previous binding, preventing accidental duplicate controls. Existing per-game profiles retain custom key maps.
- Added a selectable Performance Display setting with Off, compact FPS-only and full FPS + frame-skip overlay modes. FPS sampling runs only when a display mode is enabled, samples every 30 frames and avoids rebuilding the overlay string unless the displayed values change. Existing v1.4.0 FPS-counter preferences migrate to the full overlay; per-game profiles retain their display mode.
- Reworked the main library's selected-game side panel so long filenames, format names and playtime/status values fit the calculator's narrow right column. Added width-aware truncation across list, grid, filter labels and the game information screen.
- Refined the Settings screen with clearer category tabs, a structured options panel, improved row spacing and a more readable two-column System category containing all eight options.
- Reduced the delay after MENU exits gameplay by retaining the discovered ROM list, skipping unnecessary sorting and removing redundant full-screen redraws. Dynamic playtime sort ranks are now computed once per ROM during insertion sort. Save-state data is packed into a reusable buffer and written in bounded 16 KB chunks to reduce flash I/O calls.
- Added persistent previews for the three manual save-state slots. Each preview stores an 80 × 72 frame and its captured 64-colour palette in a per-game `.pv1`, `.pv2` or `.pv3` companion file. The latest rendered gameplay frame is now captured for in-game F3 saves as well as MENU exits, and each slot's own stored preview takes priority over the unsaved current frame. Missing or invalid thumbnails do not prevent normal state loading.
- Optimised library list redraws to process only visible rows, avoiding work for off-screen entries.
- Added a standalone Windows `.gbz` compressor with a documented command-line interface, a self-contained licensed ZX7 dependency and a CI smoke test against the emulator's existing container layout.
- Fixed F5 Notes paging offsets when moving between 2 KB windows. The previous code could reset an offset and then make it negative, allowing later scrolling to access memory before the notes buffer.
- Corrected F5 Notes filename conversion length and added regression coverage for games without a matching `.txt` file.
- Fixed ROM-library search-handle cleanup: `FindFiles()` now closes a valid `Bfile_FindFirst` handle even when a file pattern has no matches, avoiding a possible handle leak during repeated library scans.
- **F5 / launcher regression:** Latest physical-calculator testing suggests the previously reported issue is resolved. It remains in the v1.4.0 regression checklist for repeated confirmation.

## v1.3.2 - 2026-11-27

- Hardened F5 Notes loading and rendering with validated offsets, a null-terminated read buffer and bounds-checked line rendering. This addresses identified Notes memory-safety issues, but did **not** resolve the intermittent disappearing-add-ins issue, which remained under investigation.

## v1.3.1 - 2026-11-26

- Added the **F1 MENU** and **F5 NOTES** hints to the game-library footer.
- F5 opens the selected game's matching notes file from the library; its in-game Game Boy Select mapping remains unchanged.
- fx-CG50 stability patch: avoid Ptune2 calls on CG50 devices and harden shutdown cleanup. The intermittent disappearing-add-ins symptom remained unresolved after v1.3.1 and is still under investigation.

## v1.3.0 - 2026-11-26

- Redesigned the game library with persistent grid/list layouts and improved navigation.
- Added game information pages with ROM title, file size, cartridge type and memory information.
- Added favourites, recently played, playtime tracking and additional sorting options.
- Added per-game settings profiles.
- Added a three-slot save-state manager, with F3 save and F4 load actions.
- Added function-key hints for library actions.
- Reorganised settings into Performance, Display, Controls, Audio and System categories.

## v1.3.0-beta

- Prerelease testing build for the v1.3.0 feature set. This beta is archived and is not the current stable release.

---

For earlier project history, see the Git history and [published releases](https://github.com/Jzx12348/PrizmGBC/releases).


## v1.6.0 development follow-up

- Harden named-backup reads so a corrupt primary can fall back to a validated `.old` recovery copy.
- Make `PRIZMEXP.PGS` replacement rollback-safe and recover interrupted export swaps.
- Avoid import filename collisions with existing backups and orphaned temporary files.
- Guard backup rename when no game is loaded.

- Record and display backup creation time as local `HH:MM` when the calculator RTC provides it; older or imported entries without a time display `--:--`.
- Prevent the selected-backup integrity label from overlapping action feedback.
