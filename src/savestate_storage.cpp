#include "platform.h"
#include "savestate_storage.h"
#include "savestate_backup.h"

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

	if (!saveCatalogAdd(&catalog, backupName, filename, 0, expectedStateSize) ||
		!saveBackupCatalogSave(romFilename, &catalog)) {
		Bfile_DeleteEntry(target);
		free(payload);
		return false;
	}

	free(payload);
	return true;
}
