# PrizmGBC testing programme

## v1.6.0 development focus

**Documentation refresh: 1 January 2027.** The current stable release remains v1.5.0. v1.6.0 source now includes custom names at backup creation as well as rename. The remaining release gate is physical fx-CG50 validation, not another desktop-only feature claim.

The current milestone is save-state safety and backup portability. Follow the [v1.6.0 roadmap](docs/ROADMAP_v1.6.0.md). The PGSB v1 container parser and PGBI v1 catalogue have host-side CI coverage. Calculator-side catalogue persistence, the Backup Manager browser, file validation, rename/delete, protected restore, portable import/export and free-storage reporting are implemented in the current development source. These operations still require physical fx-CG50 validation and interruption testing. Do not treat a successful desktop build as hardware verification. During development, preserve a separate copy of important calculator data and test on a non-essential game save.

Planned regression areas include interrupted writes, recovery-copy selection, multiple named backups, malformed imports, wrong-ROM rejection, insufficient storage, rollback after failed restoration, preview consistency and compatibility with v1.5.0 saves.



This guide records the v1.5.0 release regression checks and provides a repeatable checklist for future development builds. The current stable release is v1.5.0. Back up important calculator data before testing any experimental build, and never rely on a single copy of important saves.

## Stable release · v1.5.0

v1.5.0 delivers Game Library Evolution: versioned library storage, custom collections with multi-collection membership, search across ROM filenames and readable internal titles, richer game metadata, and improved navigation across collections, filters and search results. The release passed its automated build and storage checks. User testing has reported no known outstanding bugs. The full scope and implementation record are documented in [ROADMAP_v1.5.0.md](docs/ROADMAP_v1.5.0.md).

Regression testing from v1.4.0 remains important. Continue checking all four themes, accent persistence, Quick Resume isolation, manual save slots and previews, MENU return, control profiles, all six built-in filters, all seven sort modes, F5 Notes and calculator launcher visibility.

## v1.6.0 Backup Manager checks

- [x] Browse the named-backup catalogue with LEFT/RIGHT and select entries with UP/DOWN.
- [x] Inspect the selected PGSB file and distinguish valid, missing and invalid files while a game is loaded.
- [x] Create a backup with a user-defined name and reject duplicate names before writing.
- [x] Rename a backup and update both the catalogue entry and PGSB header with a staged replacement.
- [x] Delete a selected backup after confirmation, without touching manual slots or unrelated files.
- [x] Restore a validated backup to the selected manual slot using a verified temporary state and recovery copy; invalidate the old slot thumbnail.
- [x] Import from `PRIZMIMP.PGS` and export to `PRIZMEXP.PGS` in the calculator storage root.
- [x] Display available storage and refuse large temporary writes when the reported free space is insufficient.
- [ ] On fx-CG50, test custom backup creation, duplicate-name rejection, browse, rename, delete, import, export and restore after a full add-in restart, including thumbnail invalidation after restore.
- [ ] Test malformed, truncated, wrong-ROM and CRC-invalid import files. Confirm the current manual slot remains unchanged.
- [ ] Interrupt rename, delete, import, export and restore at practical commit boundaries. Confirm recovery behaviour and absence of catalogue entries pointing to incomplete files.
- [ ] Confirm exported `PRIZMEXP.PGS` can be copied to a computer, renamed to `PRIZMIMP.PGS`, transferred back and imported for the same ROM.
- [ ] Verify free-storage display against the calculator's Memory application and test near-full storage conditions.

## v1.6.0 transactional save-state checks

- [ ] Save over each manual slot and confirm the new state replaces the old state only after the temporary file passes read-back size and ROM-identity checks.
- [ ] Confirm a valid previous state is retained as a recovery copy after a successful replacement.
- [ ] Simulate or interrupt a write before commit; confirm the previous primary save remains loadable.
- [ ] Simulate a missing, truncated or wrong-ROM primary state with a valid recovery copy; confirm the loader uses the recovery copy.
- [ ] Confirm a corrupt primary does not overwrite an existing recovery copy during a subsequent save.
- [ ] With no valid recovery copy, confirm a corrupt primary is preserved as a .bad file if replacement fails, and is not mistaken for a loadable slot.
- [ ] Confirm Quick Resume remains separate from the three manual slots and its recovery file does not appear as a manual slot.
- [ ] Verify the Save State Manager marks slots with recovery copies and does not mislabel ordinary saved slots.
- [x] Host-side PGSB v1 parser tests cover valid containers, payload CRC, header CRC, truncated input, unsupported versions, wrong ROM/checksum, invalid names and payload size limits. CI output: `Save-state backup container tests passed.`
- [x] Host-side PGBI v1 catalogue tests cover add, rename, remove, duplicate rejection, eight-entry capacity, ROM ownership, header and payload CRC, truncation and invalid records. CI output confirms the catalogue round-trip and validation tests pass.
- [ ] On fx-CG50, save a manual slot, press F2 in Save State Manager and confirm a named backup is created and the count increments.
- [ ] Exit and relaunch PrizmGBC; confirm the named-backup count persists for the same ROM.
- [ ] Create backups from all three manual slots and confirm each backup restores the expected state into the selected slot.
- [ ] Confirm F2 can create a backup from a valid recovery copy when the primary state is unavailable.
- [ ] Confirm the ninth backup is blocked without changing existing backups.

## v1.5.0 release regression checklist

The v1.5.0 release includes the collection manager (OPTN), library search (ALPHA), collection counts and expanded Game Information metadata. The following checklist documents the key hardware regression scenarios for future verification and maintenance:

- [ ] Start with no `PRIZM1A.DAT` or `PRIZM1B.DAT`; PrizmGBC must launch normally with no custom collections.
- [ ] Open the collection manager with OPTN. Confirm each collection shows the correct game count; assign and remove games and verify the count updates. Create with F1, rename with F2 and delete with F4 plus EXE confirmation; confirm each change survives a full add-in exit and relaunch.
- [ ] Select a ROM, assign it with F3 or EXE, add it to a second collection, then remove only one membership and confirm the other remains.
- [ ] Use F6 to view a collection and F5 to clear the active collection view. Confirm built-in filters still combine correctly.
- [ ] Delete a collection and confirm ROMs, SRAM, manual save states, previews and Quick Resume files are untouched.
- [ ] Test empty, truncated, bad-signature, unsupported-version, CRC-invalid, unterminated-string and invalid-membership-mask metadata files; the library must still launch and games must remain loadable.
- [ ] Simulate a failed or interrupted update where possible; confirm the previous valid alternating data file can still be loaded.
- [ ] Host-side regression test: confirm generation ordering selects generation `0` as newer than `0xFFFFFFFF` after the 32-bit counter wraps.
- [ ] Upgrade from stable v1.4.0 and verify settings, favourites, recent games, playtime, profiles, manual saves, previews and Quick Resume remain intact.
- [ ] Press ALPHA to search by filename and readable internal title. EXE applies, EXIT cancels and AC clears the query. Combine search with built-in filters and custom collections, including zero-result cases.
- [ ] Search `.gbz` files by their original internal Game Boy title; the raw 0x180-byte header is retained at the start of the container.
- [ ] Open Game Information for games assigned to one or more custom collections; confirm collection names appear in the library panel, multiple memberships are represented, unassigned games show `NO COLLECTION`, and the cartridge panel still reports header checksum status.
- [ ] Test the documented capacity boundaries (8 collections, 64 membership records and 16-character ASCII names) and verify a full collection store fails safely without corrupting existing data.

## Current v1.6.0 development pre-release

- **v1.6.0 development pre-release:** [Download PrizmGBC.g3a](https://github.com/Jzx12348/PrizmGBC/releases/tag/v1.6.0-development). This pre-release is automatically rebuilt from `master` after each push when the build succeeds.
- **Build history:** open the repository's [Actions](https://github.com/Jzx12348/PrizmGBC/actions) page to inspect build logs, commit details and earlier artifacts.

This pre-release tracks active v1.6.0 development. Stable users should install the [v1.5.0 stable release](https://github.com/Jzx12348/PrizmGBC/releases/tag/v1.5.0).

Do not treat an Actions artifact or archived development pre-release as a stable release. The official stable add-in is published on the [v1.5.0 release page](https://github.com/Jzx12348/PrizmGBC/releases/tag/v1.5.0).

## Before testing

- Keep a copy of important calculator data and save files.
- Record the PrizmGBC version or commit SHA.
- Record your calculator model and OS version.
- Use game files you are legally entitled to use.
- Do not send ROMs, BIOS files or copyrighted game data to the project.
- Avoid testing experimental builds with the only copy of important save data.

## Suggested test checklist

- [ ] Add-in appears in the calculator menu and launches.
- [ ] Game library opens and navigation works.
- [ ] During gameplay, use the configured F3 save shortcut for each manual slot; then open Settings → Save State Manager and confirm each saved slot shows its own thumbnail.
- [ ] Switch between slots and confirm each preview is independent rather than reusing the latest gameplay frame; restart PrizmGBC and verify saved previews persist.
- [ ] Test preview capture with both Game Boy and Game Boy Color games; confirm stored colours remain correct after returning to the manager.
- [ ] Save over a slot with the in-game F3 shortcut and confirm an old thumbnail is not left attached to the newly saved state.
- [ ] Remove or corrupt a preview companion file; confirm the save-state manager reports no preview and normal save-state loading still works.
- [ ] Launch a game, press MENU, and time the return to the library. Repeat several times and confirm the ROM list returns without a full directory rescan or missing entries.
- [ ] Repeat MENU exits with `.gb`, `.gbc` and `.gbz` games; confirm Quick Resume and battery-backed SRAM are still saved.
- [ ] Navigate all five Settings tabs; confirm the selected tab, row highlight, option values and footer hints remain aligned. On System, verify the eight options use two balanced columns with clear label/value spacing.
- [ ] Cycle through Graphite, OLED, Classic and Paper. Check the library, Settings, Game Information, Save State Manager and Notes screens for readable text, visible borders and consistent panels.
- [ ] Change the accent colour independently under each theme; verify the accent changes without replacing the selected theme palette. Exit immediately after changing theme/accent and relaunch to confirm the choice was saved.
- [ ] Restart the add-in after selecting each theme and confirm the theme and accent preferences persist.
- [ ] Upgrade from the stable v1.4.0 settings version 16; confirm theme, accent, library preferences, profiles and key mappings remain unchanged.
- [ ] If testing an older v1.4.0 development build with settings version 15, confirm its documented migration to Graphite preserves the other preferences.
- [ ] In Settings → System, move through all eight options and confirm the last row remains inside the panel without touching the footer.
- [ ] Test long ROM filenames in list and grid views; verify text truncates with an ellipsis and never overlaps the R/favourite markers or right-side panel.
- [ ] Test the longest sort and filter labels, especially MOST PLAYED and GAME BOY COLOR; verify the labels remain separated.
- [ ] Check the selected-game side panel with long filenames, Game Boy Color and compressed games, short and long playtimes, favourites and unplayed titles. No text should cross the panel edge or collide with another row.
- [ ] Open Game Information for long filenames and mapper names; verify all metadata stays within its cards.
- [ ] Cycle through all seven sort modes with LEFT/RIGHT in list view; verify order and selected-game retention.
- [ ] Test all six library filters, including empty results, and confirm returning to All restores the full library.
- [ ] Assign a physical key already used by another action; verify the two mappings swap and both actions still work.
- [ ] Save a game profile with a custom key map, change the map, then apply the profile and verify the original mapping returns.
- [ ] In Settings → System, cycle Performance Display through OFF, FPS and OVERLAY; verify each mode shows exactly the expected information.
- [ ] Select OFF and confirm no FPS text appears during gameplay; confirm FPS sampling is not required in this mode.
- [ ] Select FPS and confirm only the compact FPS value appears.
- [ ] Select OVERLAY and confirm FPS plus `FS:AUTO` or the configured `FS:n` value appears.
- [ ] Change the display mode, exit and relaunch the add-in; verify the selected mode persists.
- [ ] Save and apply a per-game profile with each display mode; verify the selected mode is restored.
- [ ] Load settings created by an earlier v1.4.0 development build; verify the old FPS ON preference migrates to OVERLAY and OFF remains OFF.
- [ ] Open the game information screen; verify internal title, filename, format, file size, mapper, ROM/RAM capacities, playtime and header checksum status.
- [ ] Test game information with valid `.gb` and `.gbc` ROMs, compressed `.gbz` files and a file with an unreadable or invalid header; confirm unavailable fields are handled cleanly.
- [ ] A legally obtained Game Boy ROM loads.
- [ ] A legally obtained Game Boy Color ROM loads.
- [ ] Controls respond correctly.
- [ ] Change the interface accent colour in Settings → System; confirm the colour updates across the library, settings, Notes and save-state screens.
- [ ] Exit and relaunch PrizmGBC; confirm the selected accent colour is retained.
- [ ] Display and scaling behave as expected.
- [ ] Audio behaves as expected, where enabled.
- [ ] Save-state save and load work.
- [ ] Returning to the library and exiting the add-in work.
- [ ] Open F5 Notes for a game with a notes file longer than 4 KB.
- [ ] Scroll down through multiple 2 KB paging windows, then scroll back to the beginning.
- [ ] Repeat F5 entry and exit, including notes files shorter than 2 KB and games with no notes file.
- [ ] Repeatedly switch between the library and F5 Notes for a game with no matching `.txt` file; confirm GB/GBC ROMs remain listed after every return.
- [ ] Repeat library scans when one or more ROM extensions have no matching files; confirm the library continues to find available games.
- [ ] Repeat navigation between the library, F5 Notes and settings over multiple sessions; confirm ROMs remain listed and installed add-ins remain visible in the calculator launcher. Latest testing suggests the previously reported regression is resolved, but broader confirmation is still required.

Not every test applies to every build. Focus on the feature or fix described in the workflow or pull request.

## Submit feedback

- [Report a bug](https://github.com/Jzx12348/PrizmGBC/issues/new?template=bug_report.yml) for crashes, regressions and unexpected behaviour.
- [Submit a compatibility report](https://github.com/Jzx12348/PrizmGBC/issues/new?template=compatibility_report.yml) for game-specific results.
- [Request a feature](https://github.com/Jzx12348/PrizmGBC/issues/new?template=feature_request.yml) for ideas and improvements.

Include the build version or commit, calculator model, OS version, reproduction steps and what happened. Screenshots are useful when they do not reveal personal information.

## Testing programme guidelines

- Testing is voluntary. You do not need to provide personal contact information.
- Be respectful and constructive when reporting results.
- Clearly distinguish confirmed results from guesses.
- Do not redistribute development builds as stable releases.
- A successful build or test on one calculator does not establish compatibility across all devices or games.

Thank you for helping make PrizmGBC more reliable.


### v1.6.0 backup recovery regression checks

- [ ] Corrupt an existing named-backup primary while retaining a valid `.old` file; inspection, rename and restore must use the recovery copy rather than report the backup as unusable.
- [ ] Export over an existing `PRIZMEXP.PGS`; force or simulate a failed final rename and confirm the previous export is preserved.
- [ ] Interrupt export after the old export is moved aside; the next export attempt must recover the previous file before proceeding.
- [ ] Place an orphaned import destination or `.tmp` file beside the ROM; importing must select another unused filename and must not overwrite the orphan.
- [ ] Attempt backup rename with no game loaded; the UI must show a clear message and must not read cartridge checksum data.

- [ ] Create a named backup and confirm the displayed `HH:MM` matches the calculator's local time; older/imported entries with no timestamp should display `--:--`.
- [ ] Trigger backup actions and confirm status feedback does not overlap the selected backup's integrity label.
