#pragma once

#include "savestate_catalog.h"

// Calculator-side PGBI catalogue persistence and PGSB backup creation.
bool saveBackupCatalogLoad(const char* romFilename, save_backup_catalog* catalog);
bool saveBackupCatalogSave(const char* romFilename, const save_backup_catalog* catalog);
enum save_backup_status {
	SAVE_BACKUP_MISSING = 0,
	SAVE_BACKUP_VALID = 1,
	SAVE_BACKUP_INVALID = 2
};

bool saveBackupGetFreeSpace(unsigned int* bytesAvailable);
save_backup_status saveBackupInspect(const char* romFilename, int entryIndex,
	unsigned char romChecksum0, unsigned char romChecksum1);
bool saveBackupRename(const char* romFilename, int entryIndex, const char* newName,
	unsigned char romChecksum0, unsigned char romChecksum1);
bool saveBackupDelete(const char* romFilename, int entryIndex);
bool saveBackupRestore(const char* romFilename, int entryIndex,
	const unsigned short* primaryStatePath, const unsigned short* recoveryStatePath,
	unsigned int expectedStateSize, unsigned char romChecksum0, unsigned char romChecksum1);
bool saveBackupExport(const char* romFilename, int entryIndex);
bool saveBackupImport(const char* romFilename, unsigned char romChecksum0, unsigned char romChecksum1);

bool saveBackupCreateFromState(const char* romFilename,
	const unsigned short* primaryStatePath, const unsigned short* recoveryStatePath,
	const char* backupName, unsigned int expectedStateSize,
	unsigned char romChecksum0, unsigned char romChecksum1);
