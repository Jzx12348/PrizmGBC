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

**Planning baseline established.** v1.6.0 development begins from stable v1.5.0. The first implementation milestone is transactional save writing and recovery detection. Named backups and portable import/export will build on that safety layer.

No v1.6.0 feature should be described as complete until its implementation, automated regression coverage and calculator testing are recorded here.
