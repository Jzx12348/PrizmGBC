#pragma once

// Portable named-backup catalogue. Kept independent of calculator APIs so
// serialization and catalogue rules can be regression-tested on desktop.
#define SAVE_CATALOG_VERSION 1
#define SAVE_CATALOG_HEADER_SIZE 56
#define SAVE_CATALOG_MAX_BACKUPS 8
#define SAVE_CATALOG_NAME_SIZE 16
#define SAVE_CATALOG_FILENAME_SIZE 32
#define SAVE_CATALOG_RECORD_SIZE 56
#define SAVE_CATALOG_MAX_FILE_SIZE (SAVE_CATALOG_HEADER_SIZE + SAVE_CATALOG_MAX_BACKUPS * SAVE_CATALOG_RECORD_SIZE)

struct save_catalog_entry {
	unsigned char used;
	char name[SAVE_CATALOG_NAME_SIZE];
	char filename[SAVE_CATALOG_FILENAME_SIZE];
	unsigned int timestamp;
	unsigned int payloadSize;
};

struct save_backup_catalog {
	char romFilename[SAVE_CATALOG_FILENAME_SIZE];
	unsigned char count;
	save_catalog_entry entries[SAVE_CATALOG_MAX_BACKUPS];
};

void saveCatalogInit(save_backup_catalog* catalog, const char* romFilename);
bool saveCatalogAdd(save_backup_catalog* catalog, const char* name,
	const char* filename, unsigned int timestamp, unsigned int payloadSize);
bool saveCatalogRename(save_backup_catalog* catalog, const char* oldName,
	const char* newName);
bool saveCatalogRemove(save_backup_catalog* catalog, const char* name);
bool saveCatalogEncode(const save_backup_catalog* catalog,
	unsigned char* output, unsigned int outputCapacity, unsigned int* outputSize);
bool saveCatalogDecode(const unsigned char* input, unsigned int inputSize,
	const char* expectedRomFilename, save_backup_catalog* catalog);
