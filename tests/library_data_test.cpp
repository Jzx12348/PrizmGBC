#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <cstddef>

#define LIBRARY_DATA_TEST
#include "library_data_test_platform.h"

static unsigned char fakeFiles[2][4096];
static size_t fakeSizes[2];
static bool fakeExists[2];
static int failWriteAfter = -1;

static int pathIndex(const unsigned short* path) {
	char name[256] = { 0 };
	for (int i = 0; i < 255 && path[i]; i++) name[i] = (char)path[i];
	if (strstr(name, "PRIZM1A.DAT")) return 0;
	if (strstr(name, "PRIZM1B.DAT")) return 1;
	return -1;
}

int Bfile_CloseFile_OS(int handle) { return (handle >= 0 && handle < 2) ? 0 : -1; }

int Bfile_CreateEntry_OS(const unsigned short* filename, int mode, size_t* size) {
	int index = pathIndex(filename);
	if (index < 0 || !size || *size > sizeof(fakeFiles[index])) return -1;
	memset(fakeFiles[index], 0, sizeof(fakeFiles[index]));
	fakeSizes[index] = *size;
	fakeExists[index] = true;
	return 0;
}

int Bfile_DeleteEntry(const unsigned short* filename) {
	int index = pathIndex(filename);
	if (index < 0) return -1;
	fakeExists[index] = false;
	fakeSizes[index] = 0;
	memset(fakeFiles[index], 0, sizeof(fakeFiles[index]));
	return 0;
}

int Bfile_GetFileSize_OS(int handle) {
	return handle >= 0 && handle < 2 && fakeExists[handle] ? (int)fakeSizes[handle] : -1;
}

int Bfile_OpenFile_OS(const unsigned short* filename, int mode, int nullValue) {
	int index = pathIndex(filename);
	return index >= 0 && fakeExists[index] ? index : -1;
}

int Bfile_ReadFile_OS(int handle, void* buffer, int size, int readPosition) {
	if (handle < 0 || handle >= 2 || !fakeExists[handle] || !buffer || size < 0) return -1;
	int offset = readPosition < 0 ? 0 : readPosition;
	if ((size_t)offset >= fakeSizes[handle]) return 0;
	size_t available = fakeSizes[handle] - (size_t)offset;
	size_t count = (size_t)size < available ? (size_t)size : available;
	memcpy(buffer, fakeFiles[handle] + offset, count);
	return (int)count;
}

int Bfile_WriteFile_OS(int handle, const void* buffer, int size) {
	if (handle < 0 || handle >= 2 || !fakeExists[handle] || !buffer || size < 0) return -1;
	size_t count = (size_t)size;
	if (failWriteAfter >= 0 && count > (size_t)failWriteAfter) count = (size_t)failWriteAfter;
	if (count > fakeSizes[handle]) count = fakeSizes[handle];
	memcpy(fakeFiles[handle], buffer, count);
	return (int)count;
}

void Bfile_StrToName_ncpy(unsigned short* destination, const char* source, size_t length) {
	if (!destination || !source) return;
	for (size_t i = 0; i < length && i < 255; i++) {
		destination[i] = (unsigned char)source[i];
		if (!source[i]) break;
	}
	destination[255] = 0;
}

#include "../src/library_data.cpp"


static void setFakeGeneration(int slot, unsigned int generation) {
	if (slot < 0 || slot >= 2 || !fakeExists[slot] || fakeSizes[slot] < 15) return;
	fakeFiles[slot][5] = (unsigned char)generation;
	fakeFiles[slot][6] = (unsigned char)(generation >> 8);
	fakeFiles[slot][7] = (unsigned char)(generation >> 16);
	fakeFiles[slot][8] = (unsigned char)(generation >> 24);
	unsigned int crc = 0xFFFFFFFFUL;
	for (size_t i = 0; i < fakeSizes[slot] - 4; i++) {
		crc ^= fakeFiles[slot][i];
		for (int bit = 0; bit < 8; bit++) {
			unsigned int mask = (unsigned int)-(int)(crc & 1);
			crc = (crc >> 1) ^ (0xEDB88320UL & mask);
		}
	}
	crc = ~crc;
	size_t offset = fakeSizes[slot] - 4;
	fakeFiles[slot][offset] = (unsigned char)crc;
	fakeFiles[slot][offset + 1] = (unsigned char)(crc >> 8);
	fakeFiles[slot][offset + 2] = (unsigned char)(crc >> 16);
	fakeFiles[slot][offset + 3] = (unsigned char)(crc >> 24);
}

static int failures = 0;
static void check(bool condition, const char* message) {
	if (!condition) {
		std::fprintf(stderr, "FAIL: %s\n", message);
		failures++;
	}
}

static void resetStore() {
	memset(fakeFiles, 0, sizeof(fakeFiles));
	memset(fakeSizes, 0, sizeof(fakeSizes));
	memset(fakeExists, 0, sizeof(fakeExists));
	failWriteAfter = -1;
	libraryDataLoad();
}

int main() {
	resetStore();
	check(libraryDataCollectionCount() == 0, "empty store starts with zero collections");
	check(libraryDataCreateCollection("Adventure"), "create first collection");
	check(libraryDataCreateCollection("Puzzle"), "create second collection");
	check(!libraryDataCreateCollection("adventure"), "collection names are unique case-insensitively");
	check(libraryDataCollectionCount() == 2, "collection count after create");

	check(libraryDataSetMembership("GAME1.GB", 0, true), "assign first collection");
	check(libraryDataSetMembership("GAME1.GB", 1, true), "assign second collection");
	check(libraryDataCollectionMask("GAME1.GB") == 3, "one game can belong to two collections");
	check(libraryDataCollectionMemberCount(0) == 1, "first collection member count");
	check(libraryDataCollectionMemberCount(1) == 1, "second collection member count");
	check(libraryDataSetMembership("GAME1.GB", 0, false), "remove only first membership");
	check(libraryDataCollectionMask("GAME1.GB") == 2, "second membership remains");
	check(libraryDataCollectionMemberCount(0) == 0, "member count updates after unassign");
	check(libraryDataCollectionMemberCount(1) == 1, "other collection count remains independent");

	check(libraryDataRenameCollection(1, "Arcade"), "rename collection");
	check(std::strcmp(libraryDataCollectionName(1), "Arcade") == 0, "renamed collection name");
	check(libraryDataDeleteCollection(0), "delete first collection");
	check(libraryDataCollectionCount() == 1, "delete shifts remaining collection");
	check(libraryDataCollectionMask("GAME1.GB") == 1, "membership bit shifts with collection deletion");
	check(libraryDataCollectionMemberCount(0) == 1, "member count follows collection deletion");

	libraryDataLoad();
	check(libraryDataCollectionCount() == 1, "data survives reload");
	check(std::strcmp(libraryDataCollectionName(0), "Arcade") == 0, "renamed data survives reload");

	resetStore();
	check(libraryDataCreateCollection("One"), "dual-slot: create generation one");
	check(libraryDataCreateCollection("Two"), "dual-slot: create generation two");
	check(libraryDataCreateCollection("Three"), "dual-slot: create generation three");
	check(libraryDataLoad(), "dual-slot: newest valid copy loads");
	check(libraryDataCollectionCount() == 3, "dual-slot: newest generation selected");
	fakeFiles[0][fakeSizes[0] - 1] ^= 0x5A;
	check(libraryDataLoad(), "dual-slot: recover from corrupt newest copy");
	check(libraryDataCollectionCount() == 2, "dual-slot: previous valid copy is retained");


	resetStore();
	check(libraryDataCreateCollection("BeforeWrap"), "generation wrap: create first slot");
	check(libraryDataCreateCollection("AfterWrap"), "generation wrap: create second slot");
	setFakeGeneration(0, 0xFFFFFFFFUL);
	setFakeGeneration(1, 0);
	check(libraryDataLoad(), "generation wrap: both slots remain valid");
	check(libraryDataCollectionCount() == 2, "generation wrap: zero is newer than FFFFFFFF");
	check(std::strcmp(libraryDataCollectionName(1), "AfterWrap") == 0,
		"generation wrap: newest wrapped generation is selected");

	resetStore();
	check(libraryDataCreateCollection("Safe"), "write-failure: create baseline");
	failWriteAfter = 5;
	check(!libraryDataCreateCollection("Interrupted"), "write-failure: partial write rejected");
	failWriteAfter = -1;
	check(libraryDataCollectionCount() == 1, "write-failure: previous data remains");
	check(libraryDataCreateCollection("Recovered"), "write-failure: later write succeeds");

	resetStore();
	check(libraryDataCreateCollection("Valid"), "corruption: create data");
	fakeFiles[0][4] = 99;
	check(!libraryDataLoad(), "unsupported version rejected");
	check(libraryDataCollectionCount() == 0, "unsupported version safely becomes empty");

	resetStore();
	check(libraryDataCreateCollection("A"), "capacity: create collection");
	for (int i = 0; i < 64; i++) {
		char filename[32];
		std::sprintf(filename, "ROM%02d.GB", i);
		check(libraryDataSetMembership(filename, 0, true), "capacity: add membership");
	}
	check(!libraryDataSetMembership("ROM64.GB", 0, true), "capacity: 65th membership rejected");
	check(libraryDataCollectionMask("ROM63.GB") == 1, "capacity: final membership remains readable");
	check(libraryDataCollectionMemberCount(0) == 64, "capacity: collection reports all 64 members");
	check(libraryDataCollectionMemberCount(1) == 0, "invalid collection count query returns zero");

	resetStore();
	check(libraryDataCreateCollection("12345678901234567") == false, "17-character collection name rejected");
	check(libraryDataCreateCollection("1234567890123456"), "16-character collection name accepted");

	resetStore();
	for (int i = 0; i < 8; i++) {
		char name[17];
		std::sprintf(name, "LIST%02d", i);
		check(libraryDataCreateCollection(name), "collection capacity: create within limit");
	}
	check(!libraryDataCreateCollection("NINTH"), "ninth collection rejected");

	resetStore();
	check(libraryDataCreateCollection("Truncated"), "truncated-file: create baseline");
	fakeSizes[0] = 4;
	check(!libraryDataLoad(), "truncated library data rejected");
	check(libraryDataCollectionCount() == 0, "truncated library data safely becomes empty");

	resetStore();
	check(libraryDataCreateCollection("Files"), "filename validation: create collection");
	check(!libraryDataSetMembership("THIS_FILENAME_IS_LONGER_THAN_31_CHARS.GB", 0, true),
		"filename longer than 31 characters is rejected");


	resetStore();
	check(libraryDataCreateCollection("Signature"), "signature validation: create baseline");
	fakeFiles[0][0] = 'X';
	check(!libraryDataLoad(), "bad signature is rejected");
	check(libraryDataCollectionCount() == 0, "bad signature safely becomes empty");

	resetStore();
	check(libraryDataCreateCollection("CRC"), "CRC validation: create baseline");
	fakeFiles[0][fakeSizes[0] - 1] ^= 0x01;
	check(!libraryDataLoad(), "CRC mismatch is rejected");

	resetStore();
	check(libraryDataCreateCollection("Malformed"), "malformed text: create baseline");
	memset(fakeFiles[0] + 11, 'A', 17);
	{
		unsigned int crc = 0xFFFFFFFFUL;
		for (size_t i = 0; i < fakeSizes[0] - 4; i++) {
			crc ^= fakeFiles[0][i];
			for (int bit = 0; bit < 8; bit++) {
				unsigned int mask = (unsigned int)-(int)(crc & 1);
				crc = (crc >> 1) ^ (0xEDB88320UL & mask);
			}
		}
		crc = ~crc;
		size_t offset = fakeSizes[0] - 4;
		fakeFiles[0][offset] = (unsigned char)crc;
		fakeFiles[0][offset + 1] = (unsigned char)(crc >> 8);
		fakeFiles[0][offset + 2] = (unsigned char)(crc >> 16);
		fakeFiles[0][offset + 3] = (unsigned char)(crc >> 24);
	}
	check(!libraryDataLoad(), "unterminated collection name is rejected even with valid CRC");

	resetStore();
	check(libraryDataCreateCollection("Mask"), "membership mask validation: create baseline");
	check(libraryDataSetMembership("MASKED.GB", 0, true), "membership mask validation: add member");
	// One collection permits only bit zero. The membership record starts after
	// the 11-byte header and 17-byte collection-name field.
	fakeFiles[1][11 + 17 + 32] = 0x80;
	{
		unsigned int crc = 0xFFFFFFFFUL;
		for (size_t i = 0; i < fakeSizes[1] - 4; i++) {
			crc ^= fakeFiles[1][i];
			for (int bit = 0; bit < 8; bit++) {
				unsigned int mask = (unsigned int)-(int)(crc & 1);
				crc = (crc >> 1) ^ (0xEDB88320UL & mask);
			}
		}
		crc = ~crc;
		size_t offset = fakeSizes[1] - 4;
		fakeFiles[1][offset] = (unsigned char)crc;
		fakeFiles[1][offset + 1] = (unsigned char)(crc >> 8);
		fakeFiles[1][offset + 2] = (unsigned char)(crc >> 16);
		fakeFiles[1][offset + 3] = (unsigned char)(crc >> 24);
	}
	check(libraryDataLoad(), "invalid membership mask falls back to the previous valid slot");
	check(libraryDataCollectionCount() == 1, "mask recovery retains collection definitions");
	check(libraryDataCollectionMask("MASKED.GB") == 0, "mask recovery discards invalid membership data");

	resetStore();
	check(libraryDataCreateCollection("Case"), "rename validation: create baseline");
	check(!libraryDataRenameCollection(0, ""), "empty collection rename is rejected");
	check(!libraryDataRenameCollection(0, "Bad/Name"), "path separators in collection names are rejected");
	check(std::strcmp(libraryDataCollectionName(0), "Case") == 0,
		"rejected rename leaves original collection unchanged");
	check(!libraryDataSetMembership("BAD\\\\PATH.GB", 0, true),
		"path separators in ROM filenames are rejected");
	check(libraryDataSetMembership("CASE.GB", 0, true), "no-op validation: initial assignment");
	check(libraryDataSetMembership("CASE.GB", 0, true), "no-op validation: repeated assignment succeeds");
	check(libraryDataCollectionMemberCount(0) == 1, "repeated assignment does not duplicate membership");
	check(libraryDataSetMembership("CASE.GB", 0, false), "no-op validation: remove assignment");
	check(libraryDataSetMembership("CASE.GB", 0, false), "no-op validation: repeated removal succeeds");
	check(libraryDataCollectionMemberCount(0) == 0, "repeated removal leaves empty membership");

	if (failures) {
		std::fprintf(stderr, "%d library-data tests failed.\n", failures);
		return 1;
	}
	std::puts("All library-data storage tests passed.");
	return 0;
}
