#include "platform.h"
#include "savestate_storage.h"
#include "savestate_backup.h"

static bool storageGetFreeSpace(unsigned int* bytesAvailable);

static unsigned int storageCurrentTimeStamp(void) {
	unsigned int hour = 0, minute = 0, second = 0, millisecond = 0;
	RTC_GetTime(&hour, &minute, &second, &millisecond);
	if (hour > 23 || minute > 59 || second > 59) return 0;
	// Store local time-of-day as seconds since midnight plus one. Zero remains
	// the explicit "time unavailable" value for older or imported catalogues.
	return hour * 3600u + minute * 60u + second + 1u;
}

static void storageBuildCatalogPath(const char* romFilename, char* output) {
	strcpy(output, "\\\\fls0\\");
	strcat(output, romFilename);
	char* extension = strrchr(output, '.');
	if (extension) *extension = 0;
	strcat(output, ".pbi");
}

static void storageToName(const char* path, unsigned short* output) {
	Bfile_StrToName_ncpy(output, path, strlen(path) + 2);
}

static bool storageReadCatalogFile(const unsigned short* path,
	const char* romFilename, save_backup_catalog* catalog) {
	int handle = Bfile_OpenFile_OS(path, READ, 0);
	if (handle < 0) return false;
	int size = Bfile_GetFileSize_OS(handle);
	if (size < SAVE_CATALOG_HEADER_SIZE || size > SAVE_CATALOG_MAX_FILE_SIZE) {
		Bfile_CloseFile_OS(handle);
		return false;
	}
	unsigned char bytes[SAVE_CATALOG_MAX_FILE_SIZE];
	Bfile_ReadFile_OS(handle, bytes, size, -1);
	Bfile_CloseFile_OS(handle);
	return saveCatalogDecode(bytes, (unsigned int)size, romFilename, catalog);
}

bool saveBackupCatalogLoad(const char* romFilename, save_backup_catalog* catalog) {
	if (!romFilename || !catalog) return false;
	char path[256];
	char recoveryPath[260];
	storageBuildCatalogPath(romFilename, path);
	strcpy(recoveryPath, path);
	strcat(recoveryPath, ".bak");
	unsigned short primary[256];
	unsigned short recovery[256];
	storageToName(path, primary);
	storageToName(recoveryPath, recovery);
	if (storageReadCatalogFile(primary, romFilename, catalog)) return true;
	if (storageReadCatalogFile(recovery, romFilename, catalog)) return true;
	saveCatalogInit(catalog, romFilename);
	return catalog->romFilename[0] != 0;
}

bool saveBackupCatalogSave(const char* romFilename, const save_backup_catalog* catalog) {
	if (!romFilename || !catalog) return false;
	unsigned char bytes[SAVE_CATALOG_MAX_FILE_SIZE];
	unsigned int size = 0;
	if (!saveCatalogEncode(catalog, bytes, sizeof(bytes), &size)) return false;

	char path[256];
	char temporaryPath[260];
	char recoveryPath[260];
	char quarantinePath[260];
	storageBuildCatalogPath(romFilename, path);
	strcpy(temporaryPath, path); strcat(temporaryPath, ".tmp");
	strcpy(recoveryPath, path); strcat(recoveryPath, ".bak");
	strcpy(quarantinePath, path); strcat(quarantinePath, ".bad");

	unsigned short primary[256], temporary[256], recovery[256], quarantine[256];
	storageToName(path, primary);
	storageToName(temporaryPath, temporary);
	storageToName(recoveryPath, recovery);
	storageToName(quarantinePath, quarantine);

	Bfile_DeleteEntry(temporary);
	size_t createSize = size;
	if (Bfile_CreateEntry_OS(temporary, CREATEMODE_FILE, &createSize)) return false;
	int handle = Bfile_OpenFile_OS(temporary, WRITE, 0);
	if (handle < 0) { Bfile_DeleteEntry(temporary); return false; }
	Bfile_WriteFile_OS(handle, bytes, (int)size);
	Bfile_CloseFile_OS(handle);

	save_backup_catalog verified;
	if (!storageReadCatalogFile(temporary, romFilename, &verified) ||
		verified.count != catalog->count) {
		Bfile_DeleteEntry(temporary);
		return false;
	}

	bool primaryExists = false;
	int primaryHandle = Bfile_OpenFile_OS(primary, READ, 0);
	if (primaryHandle >= 0) { primaryExists = true; Bfile_CloseFile_OS(primaryHandle); }
	bool primaryValid = storageReadCatalogFile(primary, romFilename, &verified);
	bool recoveryValid = storageReadCatalogFile(recovery, romFilename, &verified);
	bool movedPrimary = false;
	bool movedQuarantine = false;

	if (primaryValid) {
		Bfile_DeleteEntry(recovery);
		if (Bfile_RenameEntry(primary, recovery)) {
			Bfile_DeleteEntry(temporary);
			return false;
		}
		movedPrimary = true;
	} else if (primaryExists && recoveryValid) {
		Bfile_DeleteEntry(primary);
	} else if (primaryExists) {
		Bfile_DeleteEntry(quarantine);
		if (Bfile_RenameEntry(primary, quarantine)) {
			Bfile_DeleteEntry(temporary);
			return false;
		}
		movedQuarantine = true;
	}

	if (Bfile_RenameEntry(temporary, primary)) {
		if (movedPrimary) Bfile_RenameEntry(recovery, primary);
		else if (movedQuarantine) Bfile_RenameEntry(quarantine, primary);
		Bfile_DeleteEntry(temporary);
		return false;
	}
	return true;
}

static unsigned int storageFilenameHash(const char* value,
	unsigned char checksum0, unsigned char checksum1) {
	unsigned int hash = 2166136261u;
	while (*value) {
		hash ^= (unsigned char)*value++;
		hash *= 16777619u;
	}
	hash ^= checksum0; hash *= 16777619u;
	hash ^= checksum1; hash *= 16777619u;
	return hash;
}

static void storageBuildBackupPath(const char* filename, char* path) {
	strcpy(path, "\\\\fls0\\");
	strcat(path, filename);
}

static bool storageReadState(const unsigned short* path, unsigned char* output,
	unsigned int expectedSize, unsigned char checksum0, unsigned char checksum1) {
	int handle = Bfile_OpenFile_OS(path, READ, 0);
	if (handle < 0) return false;
	bool valid = Bfile_GetFileSize_OS(handle) == (int)expectedSize;
	if (valid) {
		Bfile_ReadFile_OS(handle, output, (int)expectedSize, -1);
		valid = output[0] == checksum0 && output[1] == checksum1;
	}
	Bfile_CloseFile_OS(handle);
	return valid;
}

static bool storageVerifyBackup(const unsigned short* path,
	const unsigned char* header, const unsigned char* payload, unsigned int payloadSize) {
	int handle = Bfile_OpenFile_OS(path, READ, 0);
	if (handle < 0) return false;
	bool valid = Bfile_GetFileSize_OS(handle) == (int)(SAVE_BACKUP_HEADER_SIZE + payloadSize);
	unsigned char checkHeader[SAVE_BACKUP_HEADER_SIZE];
	if (valid) {
		Bfile_ReadFile_OS(handle, checkHeader, sizeof(checkHeader), -1);
		valid = !memcmp(checkHeader, header, sizeof(checkHeader));
	}
	unsigned char chunk[0x4000];
	for (unsigned int offset = 0; valid && offset < payloadSize; offset += sizeof(chunk)) {
		unsigned int amount = payloadSize - offset;
		if (amount > sizeof(chunk)) amount = sizeof(chunk);
		Bfile_ReadFile_OS(handle, chunk, (int)amount, -1);
		valid = !memcmp(chunk, payload + offset, amount);
	}
	Bfile_CloseFile_OS(handle);
	return valid;
}

bool saveBackupCreateFromState(const char* romFilename,
	const unsigned short* primaryStatePath, const unsigned short* recoveryStatePath,
	const char* backupName, unsigned int expectedStateSize,
	unsigned char romChecksum0, unsigned char romChecksum1) {
	if (!romFilename || !primaryStatePath || !recoveryStatePath || !backupName ||
		expectedStateSize < 4 || expectedStateSize > SAVE_BACKUP_MAX_PAYLOAD_SIZE)
		return false;

	unsigned char* payload = (unsigned char*)malloc(expectedStateSize);
	if (!payload) return false;
	bool loaded = storageReadState(primaryStatePath, payload, expectedStateSize,
		romChecksum0, romChecksum1);
	if (!loaded) loaded = storageReadState(recoveryStatePath, payload, expectedStateSize,
		romChecksum0, romChecksum1);
	if (!loaded) { free(payload); return false; }

	save_backup_catalog catalog;
	if (!saveBackupCatalogLoad(romFilename, &catalog)) {
		free(payload);
		return false;
	}
	if (catalog.count >= SAVE_CATALOG_MAX_BACKUPS) {
		free(payload);
		return false;
	}

	int entryIndex = -1;
	for (int i = 0; i < SAVE_CATALOG_MAX_BACKUPS; i++) {
		if (!catalog.entries[i].used) { entryIndex = i; break; }
	}
	if (entryIndex < 0) { free(payload); return false; }

	unsigned int hash = storageFilenameHash(romFilename, romChecksum0, romChecksum1);
	char filename[SAVE_CATALOG_FILENAME_SIZE];
	sprintf(filename, "P%08X%02d.PGS", hash, entryIndex + 1);
	for (int i = 0; i < SAVE_CATALOG_MAX_BACKUPS; i++) {
		if (catalog.entries[i].used && !strcmp(catalog.entries[i].filename, filename)) {
			free(payload);
			return false;
		}
	}

	unsigned char header[SAVE_BACKUP_HEADER_SIZE];
	if (!saveBackupBuildHeader(header, payload, expectedStateSize, romFilename,
		backupName, romChecksum0, romChecksum1)) {
		free(payload);
		return false;
	}

	char backupPath[256], temporaryPath[260];
	storageBuildBackupPath(filename, backupPath);
	strcpy(temporaryPath, backupPath); strcat(temporaryPath, ".tmp");
	unsigned short target[256], temporary[256];
	storageToName(backupPath, target);
	storageToName(temporaryPath, temporary);
	Bfile_DeleteEntry(temporary);
	size_t createSize = SAVE_BACKUP_HEADER_SIZE + expectedStateSize;
	unsigned int freeBytes = 0;
	if (storageGetFreeSpace(&freeBytes) && freeBytes < (unsigned int)createSize + 2048) {
		free(payload);
		return false;
	}
	if (Bfile_CreateEntry_OS(temporary, CREATEMODE_FILE, &createSize)) {
		free(payload);
		return false;
	}
	int handle = Bfile_OpenFile_OS(temporary, WRITE, 0);
	if (handle < 0) {
		Bfile_DeleteEntry(temporary);
		free(payload);
		return false;
	}
	Bfile_WriteFile_OS(handle, header, sizeof(header));
	for (unsigned int offset = 0; offset < expectedStateSize; offset += 0x4000) {
		unsigned int amount = expectedStateSize - offset;
		if (amount > 0x4000) amount = 0x4000;
		Bfile_WriteFile_OS(handle, payload + offset, (int)amount);
	}
	Bfile_CloseFile_OS(handle);

	bool verified = storageVerifyBackup(temporary, header, payload, expectedStateSize);
	if (!verified) {
		Bfile_DeleteEntry(temporary);
		free(payload);
		return false;
	}
	Bfile_DeleteEntry(target);
	if (Bfile_RenameEntry(temporary, target)) {
		Bfile_DeleteEntry(temporary);
		free(payload);
		return false;
	}

	if (!saveCatalogAdd(&catalog, backupName, filename, storageCurrentTimeStamp(), expectedStateSize) ||
		!saveBackupCatalogSave(romFilename, &catalog)) {
		Bfile_DeleteEntry(target);
		free(payload);
		return false;
	}

	free(payload);
	return true;
}


static bool storageReadAndValidateBackup(const unsigned short* path,
	const char* romFilename, unsigned char checksum0, unsigned char checksum1,
	unsigned char** bytesOut, unsigned int* sizeOut) {
	int handle = Bfile_OpenFile_OS(path, READ, 0);
	if (handle < 0) return false;
	int fileSize = Bfile_GetFileSize_OS(handle);
	if (fileSize < SAVE_BACKUP_HEADER_SIZE ||
		fileSize > SAVE_BACKUP_HEADER_SIZE + SAVE_BACKUP_MAX_PAYLOAD_SIZE) {
		Bfile_CloseFile_OS(handle);
		return false;
	}
	unsigned char* bytes = (unsigned char*)malloc((unsigned int)fileSize);
	if (!bytes) { Bfile_CloseFile_OS(handle); return false; }
	Bfile_ReadFile_OS(handle, bytes, fileSize, -1);
	Bfile_CloseFile_OS(handle);
	const unsigned char* payload = 0;
	unsigned int payloadSize = 0;
	if (!saveBackupValidate(bytes, (unsigned int)fileSize, romFilename,
		checksum0, checksum1, &payload, &payloadSize)) {
		free(bytes);
		return false;
	}
	*bytesOut = bytes;
	*sizeOut = (unsigned int)fileSize;
	return true;
}

static bool storageReadBackupFile(const char* filename, const char* romFilename,
	unsigned char checksum0, unsigned char checksum1,
	unsigned char** bytesOut, unsigned int* sizeOut) {
	if (bytesOut) *bytesOut = 0;
	if (sizeOut) *sizeOut = 0;
	if (!filename || !romFilename || !bytesOut || !sizeOut) return false;
	char path[256], oldPath[260];
	storageBuildBackupPath(filename, path);
	strcpy(oldPath, path); strcat(oldPath, ".old");
	unsigned short nativePath[256], nativeOld[256];
	storageToName(path, nativePath);
	storageToName(oldPath, nativeOld);

	// Prefer the active file, but do not let a readable, corrupt replacement
	// hide the previous verified copy left by an interrupted rename.
	if (storageReadAndValidateBackup(nativePath, romFilename, checksum0,
		checksum1, bytesOut, sizeOut)) return true;

	if (!storageReadAndValidateBackup(nativeOld, romFilename, checksum0,
		checksum1, bytesOut, sizeOut)) return false;

	// The recovery copy is already validated in memory. Repair the filename
	// where possible; if the rename fails, the validated bytes remain usable
	// and the .old copy is left intact for the next attempt.
	Bfile_DeleteEntry(nativePath);
	Bfile_RenameEntry(nativeOld, nativePath);
	return true;
}

static bool storageGetFreeSpace(unsigned int* bytesAvailable) {
	if (!bytesAvailable) return false;
	static const unsigned short mediaPath[] = { 92, 92, 'f', 'l', 's', '0', 0 };
	int freeSpace[2] = { 0, 0 };
	int result = Bfile_GetMediaFree_OS((unsigned short*)mediaPath, freeSpace);
	if (result < 0) return false;
	*bytesAvailable = freeSpace[0] ? (unsigned int)freeSpace[0] : (unsigned int)freeSpace[1];
	return true;
}

bool saveBackupGetFreeSpace(unsigned int* bytesAvailable) {
	return storageGetFreeSpace(bytesAvailable);
}

static bool storageWriteTemporaryVerified(const unsigned short* temporary,
	const unsigned char* bytes, unsigned int size) {
	Bfile_DeleteEntry(temporary);
	size_t createSize = size;
	if (Bfile_CreateEntry_OS(temporary, CREATEMODE_FILE, &createSize)) return false;
	int handle = Bfile_OpenFile_OS(temporary, WRITE, 0);
	if (handle < 0) { Bfile_DeleteEntry(temporary); return false; }
	Bfile_WriteFile_OS(handle, bytes, (int)size);
	Bfile_CloseFile_OS(handle);
	handle = Bfile_OpenFile_OS(temporary, READ, 0);
	bool verified = handle >= 0 && Bfile_GetFileSize_OS(handle) == (int)size;
	unsigned char chunk[0x4000];
	for (unsigned int offset = 0; verified && offset < size; offset += sizeof(chunk)) {
		unsigned int amount = size - offset;
		if (amount > sizeof(chunk)) amount = sizeof(chunk);
		Bfile_ReadFile_OS(handle, chunk, (int)amount, -1);
		verified = !memcmp(chunk, bytes + offset, amount);
	}
	if (handle >= 0) Bfile_CloseFile_OS(handle);
	if (!verified) { Bfile_DeleteEntry(temporary); return false; }
	return true;
}

save_backup_status saveBackupInspect(const char* romFilename, int entryIndex,
	unsigned char romChecksum0, unsigned char romChecksum1) {
	if (!romFilename || entryIndex < 0 || entryIndex >= SAVE_CATALOG_MAX_BACKUPS)
		return SAVE_BACKUP_INVALID;
	save_backup_catalog catalog;
	if (!saveBackupCatalogLoad(romFilename, &catalog) ||
		!catalog.entries[entryIndex].used) return SAVE_BACKUP_MISSING;
	unsigned char* bytes = 0;
	unsigned int size = 0;
	bool valid = storageReadBackupFile(catalog.entries[entryIndex].filename,
		romFilename, romChecksum0, romChecksum1, &bytes, &size);
	if (bytes) free(bytes);
	if (valid) return SAVE_BACKUP_VALID;
	char path[256], oldPath[260];
	storageBuildBackupPath(catalog.entries[entryIndex].filename, path);
	strcpy(oldPath, path); strcat(oldPath, ".old");
	unsigned short nativePath[256], nativeOld[256];
	storageToName(path, nativePath); storageToName(oldPath, nativeOld);
	int handle = Bfile_OpenFile_OS(nativePath, READ, 0);
	if (handle >= 0) { Bfile_CloseFile_OS(handle); return SAVE_BACKUP_INVALID; }
	handle = Bfile_OpenFile_OS(nativeOld, READ, 0);
	if (handle >= 0) { Bfile_CloseFile_OS(handle); return SAVE_BACKUP_INVALID; }
	return SAVE_BACKUP_MISSING;
}

bool saveBackupRename(const char* romFilename, int entryIndex, const char* newName,
	unsigned char romChecksum0, unsigned char romChecksum1) {
	if (!romFilename || !newName || entryIndex < 0 ||
		entryIndex >= SAVE_CATALOG_MAX_BACKUPS) return false;
	save_backup_catalog catalog;
	if (!saveBackupCatalogLoad(romFilename, &catalog) ||
		!catalog.entries[entryIndex].used) return false;
	unsigned char* bytes = 0;
	unsigned int size = 0;
	if (!storageReadBackupFile(catalog.entries[entryIndex].filename, romFilename,
		romChecksum0, romChecksum1, &bytes, &size)) return false;
	const unsigned char* payload = bytes + SAVE_BACKUP_HEADER_SIZE;
	unsigned int payloadSize = size - SAVE_BACKUP_HEADER_SIZE;
	unsigned char header[SAVE_BACKUP_HEADER_SIZE];
	if (!saveBackupBuildHeader(header, payload, payloadSize, romFilename, newName,
		romChecksum0, romChecksum1)) { free(bytes); return false; }
	memcpy(bytes, header, SAVE_BACKUP_HEADER_SIZE);

	char path[256], tempPath[260], oldPath[260];
	storageBuildBackupPath(catalog.entries[entryIndex].filename, path);
	strcpy(tempPath, path); strcat(tempPath, ".tmp");
	strcpy(oldPath, path); strcat(oldPath, ".old");
	unsigned short target[256], temporary[256], previous[256];
	storageToName(path, target); storageToName(tempPath, temporary); storageToName(oldPath, previous);
	if (!storageWriteTemporaryVerified(temporary, bytes, size)) { free(bytes); return false; }
	free(bytes);
	Bfile_DeleteEntry(previous);
	if (Bfile_RenameEntry(target, previous)) { Bfile_DeleteEntry(temporary); return false; }
	if (Bfile_RenameEntry(temporary, target)) {
		Bfile_RenameEntry(previous, target);
		return false;
	}
	char oldName[SAVE_CATALOG_NAME_SIZE];
	strcpy(oldName, catalog.entries[entryIndex].name);
	if (!saveCatalogRename(&catalog, oldName, newName) ||
		!saveBackupCatalogSave(romFilename, &catalog)) {
		Bfile_DeleteEntry(target);
		Bfile_RenameEntry(previous, target);
		return false;
	}
	Bfile_DeleteEntry(previous);
	return true;
}

bool saveBackupDelete(const char* romFilename, int entryIndex) {
	if (!romFilename || entryIndex < 0 || entryIndex >= SAVE_CATALOG_MAX_BACKUPS)
		return false;
	save_backup_catalog catalog;
	if (!saveBackupCatalogLoad(romFilename, &catalog) ||
		!catalog.entries[entryIndex].used) return false;
	save_backup_catalog previous = catalog;
	char filename[SAVE_CATALOG_FILENAME_SIZE];
	strcpy(filename, catalog.entries[entryIndex].filename);
	char name[SAVE_CATALOG_NAME_SIZE];
	strcpy(name, catalog.entries[entryIndex].name);
	if (!saveCatalogRemove(&catalog, name) ||
		!saveBackupCatalogSave(romFilename, &catalog)) return false;
	char path[256], oldPath[260], tempPath[260];
	storageBuildBackupPath(filename, path);
	strcpy(oldPath, path); strcat(oldPath, ".old");
	strcpy(tempPath, path); strcat(tempPath, ".tmp");
	unsigned short nativePath[256], nativeOld[256], nativeTemp[256];
	storageToName(path, nativePath); storageToName(oldPath, nativeOld); storageToName(tempPath, nativeTemp);
	Bfile_DeleteEntry(nativePath);
	Bfile_DeleteEntry(nativeOld);
	Bfile_DeleteEntry(nativeTemp);
	int handle = Bfile_OpenFile_OS(nativePath, READ, 0);
	if (handle >= 0) Bfile_CloseFile_OS(handle);
	int oldHandle = Bfile_OpenFile_OS(nativeOld, READ, 0);
	if (oldHandle >= 0) Bfile_CloseFile_OS(oldHandle);
	int tempHandle = Bfile_OpenFile_OS(nativeTemp, READ, 0);
	if (tempHandle >= 0) Bfile_CloseFile_OS(tempHandle);
	if (handle >= 0 || oldHandle >= 0 || tempHandle >= 0) {
		saveBackupCatalogSave(romFilename, &previous);
		return false;
	}
	return true;
}

bool saveBackupRestore(const char* romFilename, int entryIndex,
	const unsigned short* primaryStatePath, const unsigned short* recoveryStatePath,
	unsigned int expectedStateSize, unsigned char romChecksum0, unsigned char romChecksum1) {
	if (!romFilename || !primaryStatePath || !recoveryStatePath ||
		entryIndex < 0 || entryIndex >= SAVE_CATALOG_MAX_BACKUPS) return false;
	save_backup_catalog catalog;
	if (!saveBackupCatalogLoad(romFilename, &catalog) ||
		!catalog.entries[entryIndex].used) return false;
	unsigned char* bytes = 0;
	unsigned int size = 0;
	if (!storageReadBackupFile(catalog.entries[entryIndex].filename, romFilename,
		romChecksum0, romChecksum1, &bytes, &size)) return false;
	const unsigned char* payload = bytes + SAVE_BACKUP_HEADER_SIZE;
	unsigned int payloadSize = size - SAVE_BACKUP_HEADER_SIZE;
	if (payloadSize != expectedStateSize || payloadSize < 2 ||
		payload[0] != romChecksum0 || payload[1] != romChecksum1) {
		free(bytes);
		return false;
	}
	char primaryText[256], temporaryText[260], recoveryText[256], badText[260];
	Bfile_NameToStr_ncpy(primaryText, primaryStatePath, 256);
	Bfile_NameToStr_ncpy(recoveryText, recoveryStatePath, 256);
	strcpy(temporaryText, primaryText); strcat(temporaryText, ".tmp");
	strcpy(badText, primaryText); strcat(badText, ".bad");
	unsigned short temporary[256], badPath[256];
	storageToName(temporaryText, temporary); storageToName(badText, badPath);
	bool staged = storageWriteTemporaryVerified(temporary, payload, payloadSize);
	free(bytes);
	if (!staged) return false;

	unsigned char* current = (unsigned char*)malloc(expectedStateSize);
	bool primaryValid = current && storageReadState(primaryStatePath, current,
		expectedStateSize, romChecksum0, romChecksum1);
	if (current) free(current);
	bool movedPrimary = false;
	bool quarantinedPrimary = false;
	if (primaryValid) {
		Bfile_DeleteEntry(recoveryStatePath);
		if (Bfile_RenameEntry(primaryStatePath, recoveryStatePath)) {
			Bfile_DeleteEntry(temporary);
			return false;
		}
		movedPrimary = true;
	} else {
		int primaryHandle = Bfile_OpenFile_OS(primaryStatePath, READ, 0);
		if (primaryHandle >= 0) {
			Bfile_CloseFile_OS(primaryHandle);
			Bfile_DeleteEntry(badPath);
			if (Bfile_RenameEntry(primaryStatePath, badPath)) {
				Bfile_DeleteEntry(temporary);
				return false;
			}
			quarantinedPrimary = true;
		}
	}
	if (Bfile_RenameEntry(temporary, primaryStatePath)) {
		if (movedPrimary) Bfile_RenameEntry(recoveryStatePath, primaryStatePath);
		else if (quarantinedPrimary) Bfile_RenameEntry(badPath, primaryStatePath);
		Bfile_DeleteEntry(temporary);
		return false;
	}
	return true;
}

bool saveBackupExport(const char* romFilename, int entryIndex) {
	if (!romFilename || entryIndex < 0 || entryIndex >= SAVE_CATALOG_MAX_BACKUPS) return false;
	save_backup_catalog catalog;
	if (!saveBackupCatalogLoad(romFilename, &catalog) || !catalog.entries[entryIndex].used) return false;
	char sourceText[256], targetText[256], tempText[260], oldText[260];
	storageBuildBackupPath(catalog.entries[entryIndex].filename, sourceText);
	strcpy(targetText, "\\\\fls0\\PRIZMEXP.PGS");
	strcpy(tempText, targetText); strcat(tempText, ".tmp");
	strcpy(oldText, targetText); strcat(oldText, ".old");
	unsigned short source[256], target[256], temporary[256], previous[256];
	storageToName(sourceText, source); storageToName(targetText, target);
	storageToName(tempText, temporary); storageToName(oldText, previous);

	// Recover an interrupted previous export before starting another one.
	int targetHandle = Bfile_OpenFile_OS(target, READ, 0);
	bool targetExists = targetHandle >= 0;
	if (targetHandle >= 0) Bfile_CloseFile_OS(targetHandle);
	int oldHandle = Bfile_OpenFile_OS(previous, READ, 0);
	bool oldExists = oldHandle >= 0;
	if (oldHandle >= 0) Bfile_CloseFile_OS(oldHandle);
	if (!targetExists && oldExists) {
		if (Bfile_RenameEntry(previous, target)) return false;
		oldExists = false;
	}
	if (targetExists && oldExists) Bfile_DeleteEntry(previous);

	int handle = Bfile_OpenFile_OS(source, READ, 0);
	if (handle < 0) return false;
	int size = Bfile_GetFileSize_OS(handle);
	if (size < SAVE_BACKUP_HEADER_SIZE || size > SAVE_BACKUP_HEADER_SIZE + SAVE_BACKUP_MAX_PAYLOAD_SIZE) {
		Bfile_CloseFile_OS(handle); return false;
	}
	unsigned char* bytes = (unsigned char*)malloc((unsigned int)size);
	if (!bytes) { Bfile_CloseFile_OS(handle); return false; }
	Bfile_ReadFile_OS(handle, bytes, size, -1); Bfile_CloseFile_OS(handle);
	const unsigned char* payload = 0;
	unsigned int payloadSize = 0;
	if (!saveBackupValidate(bytes, (unsigned int)size, romFilename, bytes[16], bytes[17], &payload, &payloadSize)) {
		free(bytes);
		return false;
	}
	bool ok = storageWriteTemporaryVerified(temporary, bytes, (unsigned int)size);
	free(bytes);
	if (!ok) return false;

	targetHandle = Bfile_OpenFile_OS(target, READ, 0);
	targetExists = targetHandle >= 0;
	if (targetHandle >= 0) Bfile_CloseFile_OS(targetHandle);
	if (targetExists) {
		Bfile_DeleteEntry(previous);
		if (Bfile_RenameEntry(target, previous)) {
			Bfile_DeleteEntry(temporary);
			return false;
		}
	}
	if (Bfile_RenameEntry(temporary, target)) {
		if (targetExists) Bfile_RenameEntry(previous, target);
		Bfile_DeleteEntry(temporary);
		return false;
	}
	Bfile_DeleteEntry(previous);
	return true;
}

bool saveBackupImport(const char* romFilename, unsigned char romChecksum0, unsigned char romChecksum1) {
	if (!romFilename) return false;
	char importText[64] = "\\\\fls0\\PRIZMIMP.PGS";
	unsigned short importPath[256];
	storageToName(importText, importPath);
	int handle = Bfile_OpenFile_OS(importPath, READ, 0);
	if (handle < 0) return false;
	int size = Bfile_GetFileSize_OS(handle);
	if (size < SAVE_BACKUP_HEADER_SIZE || size > SAVE_BACKUP_HEADER_SIZE + SAVE_BACKUP_MAX_PAYLOAD_SIZE) {
		Bfile_CloseFile_OS(handle); return false;
	}
	unsigned char* bytes = (unsigned char*)malloc((unsigned int)size);
	if (!bytes) { Bfile_CloseFile_OS(handle); return false; }
	Bfile_ReadFile_OS(handle, bytes, size, -1); Bfile_CloseFile_OS(handle);
	const unsigned char* payload = 0;
	unsigned int payloadSize = 0;
	if (!saveBackupValidate(bytes, (unsigned int)size, romFilename, romChecksum0,
		romChecksum1, &payload, &payloadSize)) { free(bytes); return false; }
	char backupName[SAVE_CATALOG_NAME_SIZE];
	memcpy(backupName, bytes + 52, sizeof(backupName));
	backupName[sizeof(backupName) - 1] = 0;
	save_backup_catalog catalog;
	if (!saveBackupCatalogLoad(romFilename, &catalog) ||
		catalog.count >= SAVE_CATALOG_MAX_BACKUPS) { free(bytes); return false; }
	int index = -1;
	for (int i = 0; i < SAVE_CATALOG_MAX_BACKUPS; i++)
		if (!catalog.entries[i].used) { index = i; break; }
	if (index < 0) { free(bytes); return false; }
	unsigned int hash = storageFilenameHash(romFilename, romChecksum0, romChecksum1);
	char filename[SAVE_CATALOG_FILENAME_SIZE];
	sprintf(filename, "I%08X%02d.PGS", hash, index + 1);
	char targetText[256], tempText[260];
	unsigned short target[256], temporary[256];
	bool foundUnusedFilename = false;
	for (int candidate = 1; candidate <= 99; candidate++) {
		sprintf(filename, "I%08X%02d.PGS", hash, candidate);
		storageBuildBackupPath(filename, targetText);
		strcpy(tempText, targetText); strcat(tempText, ".tmp");
		storageToName(targetText, target); storageToName(tempText, temporary);
		int targetHandle = Bfile_OpenFile_OS(target, READ, 0);
		bool targetExists = targetHandle >= 0;
		if (targetHandle >= 0) Bfile_CloseFile_OS(targetHandle);
		int tempHandle = Bfile_OpenFile_OS(temporary, READ, 0);
		bool tempExists = tempHandle >= 0;
		if (tempHandle >= 0) Bfile_CloseFile_OS(tempHandle);
		if (!targetExists && !tempExists) { foundUnusedFilename = true; break; }
	}
	if (!foundUnusedFilename) { free(bytes); return false; }
	bool written = storageWriteTemporaryVerified(temporary, bytes, (unsigned int)size);
	if (written) written = Bfile_RenameEntry(temporary, target) == 0;
	free(bytes);
	if (!written) return false;
	if (!saveCatalogAdd(&catalog, backupName, filename, storageCurrentTimeStamp(), payloadSize) ||
		!saveBackupCatalogSave(romFilename, &catalog)) {
		Bfile_DeleteEntry(target);
		return false;
	}
	return true;
}
