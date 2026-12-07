# v1.5.0 · Game Library Evolution

## Release objective

Make larger Game Boy and Game Boy Color libraries easier to organise and search, without changing or moving users' ROM files.

## Scope

### 1. Versioned library-data store
- Add a small, versioned data file separate from the fixed-size calculator settings record.
- Initial implementation capacity: up to 8 collections, 64 game-membership records, 16-character ASCII collection names and filenames matching the current 31-character library-name limit.
- Validate file signature, version, lengths, counts and string termination before using any stored value.
- Treat missing, corrupt or unsupported data as an empty library extension, never as a startup failure.
- Keep writes bounded and avoid rewriting the file on every navigation event.

### 2. Custom collections
- Create, rename and delete user-defined collections.
- Display the number of games assigned to each collection.
- Add one game to multiple collections.
- Add and remove games from a collection without moving, copying or renaming ROMs.
- Deleting a collection removes only its membership metadata, never ROM, SRAM, save-state, preview or Quick Resume files.
- Keep built-in filters and user collections clearly separated.

### 3. Enhanced search
- Search both the ROM filename and internal Game Boy title when the header is readable.
- Support search together with built-in filters and custom collections.
- Provide clear empty-result and clear-query behaviour.
- Preserve the selected game where possible when the result set changes.

### 4. Richer game metadata
- Present available metadata consistently: internal title, filename, format, mapper, ROM/RAM capacity, file size, playtime and collection labels.
- Handle compressed GBZ containers and unreadable headers without misclassifying container bytes as ROM metadata.
- Do not require network access, artwork downloads or external databases.

### 5. Library interaction polish
- Keep list and grid layouts readable within the fx-CG50's 384 × 216 display.
- Make the active collection and search state obvious.
- Keep library navigation responsive within the existing 64-ROM scan limit.
- Preserve selection across collection, filter, sort and search changes where the selected ROM remains visible.

## Acceptance criteria
- Upgrading from v1.4.0 preserves settings, favourites, recent games, playtime, profiles, save states, save previews and Quick Resume.
- Collection definitions and memberships survive a full add-in exit and relaunch.
- A game can belong to multiple collections.
- Deleting a collection never deletes or modifies game files or associated save data.
- Search matches filenames and readable internal titles, and combines predictably with filters/collections.
- Empty, truncated, wrong-version and malformed library-data files do not prevent startup or game loading.
- All screens fit without overlapping labels or inaccessible controls.
- Automated build succeeds and the new storage/parser logic has regression coverage.
- Physical fx-CG50 testing confirms persistence, navigation, responsiveness and upgrade safety.

## Out of scope for v1.5.0
- Save-state backup/restore redesign (planned for v1.6.0).
- Emulator CPU/GPU/audio engine rewrites.
- Online metadata lookup, cover-art downloads or cloud sync.
- Increasing the ROM scan limit unless memory profiling demonstrates it is safe.

## Implementation status

**Storage foundation implemented in `src/library_data.cpp` and `src/library_data.h`:**
- PGCL signature and versioned binary format, with generation counter and CRC-32 validation.
- Two alternating files (`PRIZM1A.DAT` and `PRIZM1B.DAT`) so the previous valid copy remains available during an update.
- Bounds checks for file size, version, counts, string termination, duplicate names, membership masks and read/write verification.
- Collection create, rename, delete and multi-collection membership operations are implemented as storage APIs.
- Startup treats absent or invalid optional metadata as an empty collection store. The fixed-size settings record is unchanged.

**Implemented in the current development source:** the library now has an OPTN collection manager with create, rename, assign/unassign, delete and collection-view actions. ALPHA opens filename/internal-title search. Search combines with built-in filters and the active custom collection, and the selected ROM is retained when it remains visible. The active collection remains labelled in the library header while search state is shown in the list status row. The collection manager also displays a live member count for each collection. Game Information displays collection memberships in the library panel and retains ROM/RAM plus header-checksum status in the cartridge panel.

**Automated coverage expanded:** `tests/library_data_test.cpp` compiles the actual storage implementation against a fake Bfile layer. It exercises collection CRUD, multi-membership, dual-slot generation selection and recovery, partial writes, bad signatures, CRC mismatch, unterminated strings with a valid CRC, unsupported versions, truncated files, invalid membership masks, invalid names and paths, idempotent membership changes, filename/name limits and capacity boundaries. The Windows CI workflow runs this suite.

**Still unverified:** physical fx-CG50 persistence, actual Bfile failure behaviour, text-entry interaction and UI layout. The development build remains experimental; host tests and a successful build do not replace calculator testing.

## Remaining validation before stable release
1. Run the host-side storage regression suite, including 32-bit generation wrap-around and fallback to the previous valid slot.
2. Verify dual-slot recovery and write-failure behaviour on a physical fx-CG50.
3. Test collection creation, rename, membership, live counts, deletion and filter persistence on hardware.
4. Test filename and internal-title search, including GBZ header handling, cancellation, clearing and empty results.
5. Verify the Game Information layout and all metadata fields on the 384 × 216 display.
6. Complete upgrade/regression scenarios from v1.4.0 and refine navigation based on physical testing.

The current feature scope is implemented. These are validation and hardware-driven refinement tasks, not claims that calculator testing has already passed.