#pragma once

// User-created library collections are stored separately from emulator_settings.
// This keeps the fixed-size settings record and its migration history unchanged.

#define LIBRARY_DATA_MAX_COLLECTIONS 8
#define LIBRARY_DATA_MAX_MEMBERSHIPS 64
#define LIBRARY_DATA_COLLECTION_NAME 17
#define LIBRARY_DATA_ROM_NAME 32

bool libraryDataLoad();
bool libraryDataSave();
int libraryDataCollectionCount();
const char* libraryDataCollectionName(int index);
int libraryDataCollectionMemberCount(int collectionIndex);
unsigned char libraryDataCollectionMask(const char* romFilename);
bool libraryDataCreateCollection(const char* name);
bool libraryDataRenameCollection(int index, const char* name);
bool libraryDataDeleteCollection(int index);
bool libraryDataSetMembership(const char* romFilename, int collectionIndex, bool assigned);
