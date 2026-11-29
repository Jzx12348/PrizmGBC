# v1.5.0 · Game Library Evolution

## Release objective

Make larger Game Boy and Game Boy Color libraries easier to organise and search, without changing or moving users' ROM files.

## Scope

### 1. Versioned library-data store
- Add a small, versioned data file separate from the fixed-size calculator settings record.
- Validate file signature, version, lengths, counts and string termination before using any stored value.
- Treat missing, corrupt or unsupported data as an empty library extension, never as a startup failure.
- Keep writes bounded and avoid rewriting the file on every navigation event.

### 2. Custom collections
- Create, rename and delete user-defined collections.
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

## Implementation order
1. Inspect available fx-CG50 file APIs and define the versioned library-data format.
2. Implement defensive read/write helpers and host-side format tests where possible.
3. Add collection CRUD and membership operations.
4. Integrate collection selection into library navigation.
5. Add filename/internal-title search.
6. Extend Game Information and test upgrade/regression scenarios.