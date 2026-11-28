# Development build testing programme

The testing programme helps identify regressions and compatibility problems before changes become stable releases.

Development builds are experimental. They may contain unfinished features, bugs or save-state incompatibilities. Use them only if you are comfortable testing software that may not work as expected.

## Current development focus

The v1.4.0 development cycle includes configurable interface accents, library filters, F1 Quick Launch, per-game Quick Resume autosaves, visible-row library rendering and the F5 / ROM-search stability fixes. The previously reported F5 / launcher regression appears resolved in the latest physical-calculator testing. Please keep repeating the no-notes-file test and launcher visibility check while testing new builds.

## Where to find development builds

1. Open the repository's [Actions](https://github.com/Jzx12348/PrizmGBC/actions) page.
2. Select a recent successful build workflow run.
3. Check its Artifacts section for a downloadable build, if an artifact was produced.
4. Read the workflow run and commit details so you know exactly which source revision you are testing.

Not every workflow run necessarily publishes a downloadable artifact. If no artifact is attached, there is no development build available from that run.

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
