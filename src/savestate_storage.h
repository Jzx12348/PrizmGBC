#pragma once

#include "savestate_catalog.h"

// Calculator-side PGBI catalogue persistence and PGSB backup creation.
bool saveBackupCatalogLoad(const char* romFilename, save_backup_catalog* catalog);
bool saveBackupCatalogSave(const char* romFilename, const save_backup_catalog* catalog);
bool saveBackupCreateFromState(const char* romFilename,
	const unsigned short* primaryStatePath, const unsigned short* recoveryStatePath,
	const char* backupName, unsigned int expectedStateSize,
	unsigned char romChecksum0, unsigned char romChecksum1);
