## A Game Boy and Game Boy Color emulator for the Casio fx-CG50.

*Stable release v1.5.0.*

v1.5.0 introduces **Game Library Evolution**, making larger game libraries easier to organise, search and manage.

## New features

- **Custom collections:** Create, rename and delete up to eight custom game collections.
- **Multiple collection memberships:** Assign individual games to multiple collections without moving or renaming ROM files.
- **Collection game counts:** See how many games belong to each collection directly in the collection manager.
- **Enhanced library search:** Search by ROM filename and readable internal Game Boy title.
- **Combined filtering:** Combine search queries with built-in library filters and custom collections.
- **Versioned library storage:** Introduces versioned PGCL storage with CRC-32 validation, generation tracking and alternating storage files for improved data integrity and recovery.
- **Expanded Game Information:** View collection memberships alongside game and cartridge metadata.
- **GBZ metadata preservation:** Compressed games retain their original ROM header information, allowing cartridge metadata to remain accessible.

## Improvements

- Improved library state indicators for active collections and searches.
- Better selection preservation when changing collections and filters.
- Hardened storage recovery, including wrap-safe generation-counter handling.
- Improved handling of corrupted, truncated and unsupported library data.
- Expanded automated regression coverage for storage integrity, recovery and write-failure scenarios.

## Testing

- Windows SDK build completed successfully.
- Library metadata storage regression tests passed.
- GBZ compressor build and smoke tests passed.
- User testing reported no known outstanding bugs.

## Compatibility

Designed for the Casio fx-CG50.

PrizmGBC does not include commercial game ROMs. Use only game files you are legally entitled to use.
