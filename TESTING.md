# Development build testing programme

The testing programme helps identify regressions and compatibility problems before changes become stable releases.

Development builds are experimental. They may contain unfinished features, bugs or save-state incompatibilities. Use them only if you are comfortable testing software that may not work as expected.

## Current development focus

The current v1.4.0 development build includes four complete interface themes (Graphite, OLED, Classic and Paper) with independent accent colours, Quick Resume, F1 Quick Launch, the redesigned game information screen, six library filters, seven sort modes, safer control remapping, per-game control-profile persistence, a selectable Performance Display (Off, FPS or full FPS + frame-skip overlay), optimized FPS sampling, a refined Settings layout, faster cached-library return after MENU, persistent per-slot save-state previews, and the F5 / ROM-search stability fixes. The previously reported F5 / launcher regression appears resolved in physical testing; keep repeating the no-notes-file and launcher visibility checks.

All planned v1.4.0 features are implemented in the current development source. The four themes and the v1.4 settings upgrade need physical-calculator testing.

## Where to find development builds

- **Latest v1.4.0 development pre-release:** [Download PrizmGBC.g3a](https://github.com/Jzx12348/PrizmGBC/releases/tag/v1.4.0-development). This pre-release is automatically rebuilt from `master` after each push when the build succeeds.
- **Build history:** open the repository's [Actions](https://github.com/Jzx12348/PrizmGBC/actions) page to inspect build logs, commit details and earlier artifacts.

The development tag is intentionally updated as new commits are published. Check the release page's updated date and source commit before testing.

Do not treat an Actions build as a stable release. The official stable add-in is published on the [Releases page](https://github.com/Jzx12348/PrizmGBC/releases).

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
- [ ] Upgrade from a v1.4.0 development build with settings version 15; confirm it defaults to Graphite while preserving other preferences, library data, profiles and key mappings.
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
