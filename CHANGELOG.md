# Changelog

All notable user-facing changes to PrizmGBC are documented here. New development changes should be recorded under **Unreleased** as they are merged. When a version is published, move the relevant entries into a dated version section and keep the GitHub release notes consistent.

## Unreleased · v1.5.0 development

- **Game Library Evolution implementation complete for the current scope.** The versioned library-data store is separate from the fixed-size settings record and uses a PGCL signature, generation counter, CRC-32 validation and alternating recovery files.
- **Collections UI:** Added the OPTN collection manager with create, rename, assign/unassign, delete and collection-view actions. Each collection now displays its current number of assigned games.
- **Search:** Added ALPHA search across ROM filenames and readable internal Game Boy titles. Search combines with built-in filters and active collections; selection is retained when possible.
- **GBZ metadata:** Read the preserved raw 0x180-byte header at the start of `.gbz` containers, allowing title and cartridge metadata to be searched and displayed safely.
- **Game Information:** Give collection memberships a dedicated library row, keep cartridge checksum status visible alongside ROM/RAM details, and retain the active collection label in the library header while search remains active.
- **Game Information metadata:** Show internal title, filename, format, file size, mapper, ROM/RAM capacity, header checksum, playtime and collection memberships, with bounded text fitting for the calculator display.
- **Storage recovery hardening:** Made generation ordering explicitly safe across 32-bit counter wrap-around, preserving correct newest-slot selection even when the counter rolls from `0xFFFFFFFF` to `0`.
- **Tests:** Expanded the host-side regression harness around the actual storage implementation with a fake Bfile layer. Coverage includes CRUD, multi-membership, dual-slot recovery, generation wrap-around, partial writes, bad signatures, CRC mismatch, unterminated strings, invalid membership masks, invalid names/paths, idempotent membership changes and capacity limits.
- **Validation remaining:** Physical fx-CG50 testing is still required for Bfile persistence/recovery, text entry, screen layout, navigation and v1.4.0 upgrade safety.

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
