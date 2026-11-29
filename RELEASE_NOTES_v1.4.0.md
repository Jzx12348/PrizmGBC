## A Game Boy and Game Boy Color emulator for the Casio fx-CG50.

*Stable release v1.4.0.*

v1.4.0 is a major usability and personalisation update, bringing four complete interface themes, Quick Resume, expanded library management, save-state previews and performance improvements.

## New features

- **Four complete interface themes:** Choose Graphite, OLED, Classic or Paper. Each theme updates the full interface palette, including backgrounds, panels, cards, borders, text and warning states.
- **Independent accent colours:** Choose Mint, Cyan, Gold or Amber independently of the selected theme. Theme and accent preferences are saved immediately.
- **Quick Resume:** Each game has a dedicated automatic resume state, separate from the three manual save slots.
- **F1 Quick Launch:** Launch the most recently played game directly from the library and restore its Quick Resume state when available.
- **Six library filters:** All, Favourites, Recently Played, Unplayed, Game Boy Color and Compressed.
- **Seven sort modes:** Name A–Z, Recent, Favourites, Most Played, Name Z–A, Least Played and Unplayed First.
- **Redesigned Game Information:** View game identity, ROM filename, mapper, memory capacities, file size, playtime and header-checksum status. Compressed `.gbz` containers are identified without interpreting compressed data as a raw ROM header.
- **Per-slot save-state previews:** Each manual slot has its own persistent 80 × 72 thumbnail and captured colour palette. Previews are stored separately from save-state data and do not interfere with Quick Resume.
- **Smarter control remapping:** Assigning a physical key already used by another action swaps the existing binding. Per-game profiles preserve custom key maps.
- **Selectable Performance Display:** Choose Off, FPS-only or the full FPS + frame-skip overlay. Sampling runs only when enabled, and display text is refreshed only when values change.

## Improvements

- **Faster MENU return:** Reuse the in-memory ROM library, avoid unnecessary sorting and remove redundant full-screen redraws when returning from gameplay.
- **Reduced save-state write overhead:** Reuse a staging buffer and write save-state data in bounded 16 KB chunks.
- **More responsive library:** Render only visible rows and cache dynamic sort ranks during insertion sorting.
- **Improved library layout:** Refine the selected-game side panel and fit long filenames, status labels and metadata safely within the calculator display.
- **Settings redesign:** Use clearer category tabs and a two-column System page for all eight options.
- **F5 Notes reliability:** Fix paging offsets and filename conversion handling, and close ROM-library search handles correctly when no matching files are found.

## Testing

The v1.4.0 development build has been tested on physical Casio fx-CG50 hardware. Automated Windows builds also compile the calculator add-in and the standalone GBZ compressor, with a smoke test for the GBZ output structure.

Back up important calculator data before updating. Keep manual save-state files and Quick Resume data when transferring to a new version.

## Compatibility

- Casio fx-CG50
- Game Boy `.gb` ROMs
- Game Boy Color `.gbc` ROMs
- Optional inherited `.gbz` compressed ROM format

PrizmGBC does not include commercial game ROMs. Use only game files you are legally entitled to use.