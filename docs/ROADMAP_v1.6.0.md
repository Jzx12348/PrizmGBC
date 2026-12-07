# v1.6.0 · Save-State Management

## Release objective

Make save-state management safer and more flexible without changing the existing three manual slots or Quick Resume behaviour. A failed save, import or restore must never silently destroy the last known-good state.

## Planned feature scope

### 1. Transactional save writes
- Write new state data to a temporary file first.
- Verify the completed file size and state identity before replacing the active slot.
- Retain the previous valid state as a recovery copy.
- Recover from an interrupted replacement on the next load.
- Keep Quick Resume isolated from manual slots.

### 2. Named per-game backups
- Create multiple named backups for each game.
- Display backup names, timestamps where available, file sizes and validation status.
- Rename and delete backups without touching the active save or other games.
- Enforce clear per-game and storage limits, with safe failure when full.

### 3. Import and export
- Define a documented, versioned backup container independent of raw emulator memory layouts.
- Export a selected backup to a user-accessible file.
- Import a compatible backup only after validating its signature, version, lengths, checksum and ROM identity.
- Reject truncated, corrupt, unsupported or mismatched files before changing any active save.
- Keep the existing raw save-state format readable for backwards compatibility.

### 4. Protected restore flow
- Validate the selected backup before showing the final confirmation.
- Preserve the current active slot before restoration.
- Stage restored data and verify it before committing.
- Roll back to the previous valid state if any write or verification step fails.
- Keep preview files paired with the state they describe, and invalidate stale previews.

### 5. Storage visibility and interface
- Show each backup's size and the calculator's available storage.
- Explain why an import or backup cannot be completed when space is insufficient.
- Integrate backup browsing, creation, import/export and restore into the existing Save State Manager.
- Keep all controls legible on the 384 × 216 display and preserve the existing F3/F4 shortcuts.

## Acceptance criteria

- Existing v1.5.0 manual slots, previews and Quick Resume remain readable after upgrading.
- A failed or interrupted save cannot replace the only valid copy of a slot.
- A valid recovery copy can be detected and restored after an interrupted write.
- Named backups remain associated with the correct ROM and survive a full add-in exit.
- Invalid, truncated, unsupported and wrong-ROM imports leave active saves unchanged.
- Restoring a backup first preserves the current slot and can roll back on failure.
- Backup deletion never removes ROMs, SRAM, settings, collections or unrelated save files.
- Storage limits and insufficient-space conditions are handled without corruption.
- Automated host-side tests cover the backup container parser, CRC validation, ROM identity, size limits, truncated input, write failures and recovery selection.
- Windows SDK build and CI regression tests pass. Physical fx-CG50 testing is still required before stable release.

## Out of scope

- Cloud synchronisation or network storage.
- Automatic online save sharing.
- Changes to the emulator CPU, GPU or audio engines.
- Removing the existing three manual slots or Quick Resume.

## Development status

**Milestone 1 implemented:** transactional save writes and recovery detection. Manual slots and Quick Resume write to a temporary file, verify the completed file size and ROM checksum identity, and only then replace the active state. A previous valid state is retained as a `.bak` recovery copy. If the primary state is missing, truncated or belongs to another ROM, the loader checks the recovery copy. The Save State Manager marks slots with a recovery copy.

**Milestone 2 foundation implemented and covered by host-side tests:** PGSB v1 provides a versioned backup container with ROM identity, payload length, header CRC-32 and payload CRC-32. PGBI v1 stores up to eight named backup entries per ROM, including a backup filename, timestamp field and payload size. It supports add, rename and remove operations, rejects duplicate names and filenames, validates ROM ownership, and checks the header and records before accepting a catalogue. Both formats are independent of calculator APIs so their data handling can be tested on a desktop host.

The Windows SDK build, library metadata tests, PGSB container tests, PGBI catalogue tests and GBZ compressor smoke test passed in [GitHub Actions run 47946421427](https://github.com/Jzx12348/PrizmGBC/actions/runs/47946421427). The catalogue tests cover add, rename, remove, duplicate rejection, eight-entry capacity, ROM ownership, header and payload CRC, truncation and invalid records. Subsequent website-only changes do not alter the calculator code.

**Next implementation phase:** connect PGBI to calculator-side persistent storage, create real PGSB backup files from verified save states, and add create/list/rename/delete actions to the Save State Manager. Then implement validated import/export, protected restore with rollback, and storage reporting. Physical fx-CG50 testing of the save recovery path and the complete backup workflow remains outstanding. The host-side tests do not replace hardware testing.
