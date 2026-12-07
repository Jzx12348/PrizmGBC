#ifdef LIBRARY_DATA_TEST
#include "../tests/library_data_test_platform.h"
#else
#include "platform.h"
#endif
#include "library_data.h"

#define LIBRARY_DATA_VERSION 1
#define LIBRARY_DATA_HEADER_SIZE 11
#define LIBRARY_DATA_CRC_SIZE 4
#define LIBRARY_DATA_MAX_SIZE (LIBRARY_DATA_HEADER_SIZE + (LIBRARY_DATA_MAX_COLLECTIONS * LIBRARY_DATA_COLLECTION_NAME) + (LIBRARY_DATA_MAX_MEMBERSHIPS * (LIBRARY_DATA_ROM_NAME + 1)) + LIBRARY_DATA_CRC_SIZE)

struct library_membership {
	char filename[LIBRARY_DATA_ROM_NAME];
	unsigned char mask;
};

struct library_data_state {
	unsigned char collectionCount;
	unsigned char membershipCount;
	char collectionNames[LIBRARY_DATA_MAX_COLLECTIONS][LIBRARY_DATA_COLLECTION_NAME];
	library_membership memberships[LIBRARY_DATA_MAX_MEMBERSHIPS];
};

static library_data_state data;
static library_data_state candidate;
static unsigned char ioBuffer[LIBRARY_DATA_MAX_SIZE];
static bool dataLoaded = false;
static int activeSlot = -1;
static unsigned int activeGeneration = 0;

static const char* slotPath(int slot) {
	return slot == 0 ? "\\\\fls0\\PRIZM1A.DAT" : "\\\\fls0\\PRIZM1B.DAT";
}

static void toFileName(unsigned short* output, int slot) {
	const char* path = slotPath(slot);
	Bfile_StrToName_ncpy(output, path, strlen(path) + 2);
}

static unsigned int readU32(const unsigned char* p) {
	return (unsigned int)p[0] |
		((unsigned int)p[1] << 8) |
		((unsigned int)p[2] << 16) |
		((unsigned int)p[3] << 24);
}

static void writeU32(unsigned char* p, unsigned int value) {
	p[0] = (unsigned char)value;
	p[1] = (unsigned char)(value >> 8);
	p[2] = (unsigned char)(value >> 16);
	p[3] = (unsigned char)(value >> 24);
}

static unsigned int crc32(const unsigned char* bytes, int length) {
	unsigned int crc = 0xFFFFFFFFUL;
	for (int i = 0; i < length; i++) {
		crc ^= bytes[i];
		for (int bit = 0; bit < 8; bit++) {
			unsigned int mask = (unsigned int)-(int)(crc & 1);
			crc = (crc >> 1) ^ (0xEDB88320UL & mask);
		}
	}
	return ~crc;
}

static int serializedSize(const library_data_state& state) {
	return LIBRARY_DATA_HEADER_SIZE +
		(state.collectionCount * LIBRARY_DATA_COLLECTION_NAME) +
		(state.membershipCount * (LIBRARY_DATA_ROM_NAME + 1)) +
		LIBRARY_DATA_CRC_SIZE;
}

static bool validText(const char* text, int capacity, bool allowEmpty) {
	if (!text) return false;
	int length = 0;
	while (length < capacity && text[length]) {
		unsigned char ch = (unsigned char)text[length];
		if (ch < 32 || ch > 126 || ch == '/' || ch == 92) return false;
		length++;
	}
	if (length == capacity) return false;
	return allowEmpty || length > 0;
}

static int compareInsensitive(const char* a, const char* b) {
	while (*a && *b) {
		char left = *a++;
		char right = *b++;
		if (left >= 'A' && left <= 'Z') left = (char)(left - 'A' + 'a');
		if (right >= 'A' && right <= 'Z') right = (char)(right - 'A' + 'a');
		if (left != right) return left < right ? -1 : 1;
	}
	if (*a) return 1;
	if (*b) return -1;
	return 0;
}

static bool validateState(const library_data_state& state) {
	if (state.collectionCount > LIBRARY_DATA_MAX_COLLECTIONS ||
		state.membershipCount > LIBRARY_DATA_MAX_MEMBERSHIPS) return false;
	for (int i = 0; i < state.collectionCount; i++) {
		if (!validText(state.collectionNames[i], LIBRARY_DATA_COLLECTION_NAME, false)) return false;
		for (int j = 0; j < i; j++) {
			if (!compareInsensitive(state.collectionNames[i], state.collectionNames[j])) return false;
		}
	}
	unsigned char allowedMask = state.collectionCount == 8 ? 0xFF :
		(unsigned char)((1U << state.collectionCount) - 1U);
	for (int i = 0; i < state.membershipCount; i++) {
		const library_membership& item = state.memberships[i];
		if (!validText(item.filename, LIBRARY_DATA_ROM_NAME, false) ||
			!item.mask || (item.mask & (unsigned char)~allowedMask)) return false;
		for (int j = 0; j < i; j++) {
			if (!strcmp(item.filename, state.memberships[j].filename)) return false;
		}
	}
	return true;
}

static bool decodeSlot(int slot, library_data_state& output, unsigned int& generation) {
	unsigned short path[256];
	toFileName(path, slot);
	int handle = Bfile_OpenFile_OS(path, READ, 0);
	if (handle < 0) return false;
	int length = Bfile_GetFileSize_OS(handle);
	if (length < LIBRARY_DATA_HEADER_SIZE + LIBRARY_DATA_CRC_SIZE ||
		length > LIBRARY_DATA_MAX_SIZE) {
		Bfile_CloseFile_OS(handle);
		return false;
	}
	int bytesRead = Bfile_ReadFile_OS(handle, ioBuffer, length, 0);
	Bfile_CloseFile_OS(handle);
	if (bytesRead != length) return false;
	if (ioBuffer[0] != 'P' || ioBuffer[1] != 'G' ||
		ioBuffer[2] != 'C' || ioBuffer[3] != 'L' ||
		ioBuffer[4] != LIBRARY_DATA_VERSION) return false;

	unsigned int storedCrc = readU32(ioBuffer + length - LIBRARY_DATA_CRC_SIZE);
	if (crc32(ioBuffer, length - LIBRARY_DATA_CRC_SIZE) != storedCrc) return false;

	memset(&output, 0, sizeof(output));
	generation = readU32(ioBuffer + 5);
	output.collectionCount = ioBuffer[9];
	output.membershipCount = ioBuffer[10];
	if (output.collectionCount > LIBRARY_DATA_MAX_COLLECTIONS ||
		output.membershipCount > LIBRARY_DATA_MAX_MEMBERSHIPS) return false;
	if (serializedSize(output) != length) return false;

	int offset = LIBRARY_DATA_HEADER_SIZE;
	for (int i = 0; i < output.collectionCount; i++) {
		memcpy(output.collectionNames[i], ioBuffer + offset, LIBRARY_DATA_COLLECTION_NAME);
		offset += LIBRARY_DATA_COLLECTION_NAME;
	}
	for (int i = 0; i < output.membershipCount; i++) {
		memcpy(output.memberships[i].filename, ioBuffer + offset, LIBRARY_DATA_ROM_NAME);
		offset += LIBRARY_DATA_ROM_NAME;
		output.memberships[i].mask = ioBuffer[offset++];
	}
	if (!validateState(output)) {
		memset(&output, 0, sizeof(output));
		return false;
	}
	return true;
}

static bool encodeCurrent(unsigned int generation, int& length) {
	if (!validateState(data)) return false;
	length = serializedSize(data);
	memset(ioBuffer, 0, length);
	ioBuffer[0] = 'P'; ioBuffer[1] = 'G'; ioBuffer[2] = 'C'; ioBuffer[3] = 'L';
	ioBuffer[4] = LIBRARY_DATA_VERSION;
	writeU32(ioBuffer + 5, generation);
	ioBuffer[9] = data.collectionCount;
	ioBuffer[10] = data.membershipCount;
	int offset = LIBRARY_DATA_HEADER_SIZE;
	for (int i = 0; i < data.collectionCount; i++) {
		memcpy(ioBuffer + offset, data.collectionNames[i], LIBRARY_DATA_COLLECTION_NAME);
		offset += LIBRARY_DATA_COLLECTION_NAME;
	}
	for (int i = 0; i < data.membershipCount; i++) {
		memcpy(ioBuffer + offset, data.memberships[i].filename, LIBRARY_DATA_ROM_NAME);
		offset += LIBRARY_DATA_ROM_NAME;
		ioBuffer[offset++] = data.memberships[i].mask;
	}
	writeU32(ioBuffer + offset, crc32(ioBuffer, offset));
	return true;
}

bool libraryDataLoad() {
	unsigned int generationA = 0, generationB = 0;
	bool validA = decodeSlot(0, candidate, generationA);
	if (validA) memcpy(&data, &candidate, sizeof(data));

	bool validB = decodeSlot(1, candidate, generationB);
	if (validB && (!validA || (generationB != generationA && (unsigned int)(generationB - generationA) < 0x80000000UL))) {
		memcpy(&data, &candidate, sizeof(data));
		activeSlot = 1;
		activeGeneration = generationB;
	} else if (validA) {
		activeSlot = 0;
		activeGeneration = generationA;
	} else {
		memset(&data, 0, sizeof(data));
		activeSlot = -1;
		activeGeneration = 0;
	}
	dataLoaded = true;
	return validA || validB;
}
bool libraryDataSave() {
	if (!dataLoaded) libraryDataLoad();
	unsigned int nextGeneration = activeGeneration + 1;
	int length = 0;
	if (!encodeCurrent(nextGeneration, length)) return false;

	int targetSlot = activeSlot == 0 ? 1 : 0;
	unsigned short path[256];
	toFileName(path, targetSlot);
	Bfile_DeleteEntry(path);
	size_t fileSize = (size_t)length;
	if (Bfile_CreateEntry_OS(path, CREATEMODE_FILE, &fileSize)) return false;
	int handle = Bfile_OpenFile_OS(path, WRITE, 0);
	if (handle < 0) {
		Bfile_DeleteEntry(path);
		return false;
	}
	int bytesWritten = Bfile_WriteFile_OS(handle, ioBuffer, length);
	Bfile_CloseFile_OS(handle);
	if (bytesWritten != length) {
		Bfile_DeleteEntry(path);
		return false;
	}

	unsigned int verifiedGeneration = 0;
	if (!decodeSlot(targetSlot, candidate, verifiedGeneration) ||
		verifiedGeneration != nextGeneration) return false;
	activeSlot = targetSlot;
	activeGeneration = nextGeneration;
	return true;
}

int libraryDataCollectionCount() {
	if (!dataLoaded) libraryDataLoad();
	return data.collectionCount;
}

const char* libraryDataCollectionName(int index) {
	if (!dataLoaded) libraryDataLoad();
	if (index < 0 || index >= data.collectionCount) return "";
	return data.collectionNames[index];
}

int libraryDataCollectionMemberCount(int collectionIndex) {
	if (!dataLoaded) libraryDataLoad();
	if (collectionIndex < 0 || collectionIndex >= data.collectionCount) return 0;
	unsigned char bit = (unsigned char)(1U << collectionIndex);
	int count = 0;
	for (int i = 0; i < data.membershipCount; i++) {
		if (data.memberships[i].mask & bit) count++;
	}
	return count;
}

unsigned char libraryDataCollectionMask(const char* romFilename) {
	if (!dataLoaded) libraryDataLoad();
	if (!romFilename || !romFilename[0]) return 0;
	for (int i = 0; i < data.membershipCount; i++) {
		if (!strcmp(data.memberships[i].filename, romFilename)) return data.memberships[i].mask;
	}
	return 0;
}

bool libraryDataCreateCollection(const char* name) {
	if (!dataLoaded) libraryDataLoad();
	if (!validText(name, LIBRARY_DATA_COLLECTION_NAME, false) ||
		data.collectionCount >= LIBRARY_DATA_MAX_COLLECTIONS) return false;
	for (int i = 0; i < data.collectionCount; i++) {
		if (!compareInsensitive(data.collectionNames[i], name)) return false;
	}
	strncpy(data.collectionNames[data.collectionCount], name, LIBRARY_DATA_COLLECTION_NAME - 1);
	data.collectionCount++;
	if (libraryDataSave()) return true;
	libraryDataLoad();
	return false;
}

bool libraryDataRenameCollection(int index, const char* name) {
	if (!dataLoaded) libraryDataLoad();
	if (index < 0 || index >= data.collectionCount ||
		!validText(name, LIBRARY_DATA_COLLECTION_NAME, false)) return false;
	for (int i = 0; i < data.collectionCount; i++) {
		if (i != index && !compareInsensitive(data.collectionNames[i], name)) return false;
	}
	memset(data.collectionNames[index], 0, LIBRARY_DATA_COLLECTION_NAME);
	strncpy(data.collectionNames[index], name, LIBRARY_DATA_COLLECTION_NAME - 1);
	if (libraryDataSave()) return true;
	libraryDataLoad();
	return false;
}

bool libraryDataDeleteCollection(int index) {
	if (!dataLoaded) libraryDataLoad();
	if (index < 0 || index >= data.collectionCount) return false;
	for (int i = index; i < data.collectionCount - 1; i++) {
		memcpy(data.collectionNames[i], data.collectionNames[i + 1], LIBRARY_DATA_COLLECTION_NAME);
	}
	memset(data.collectionNames[data.collectionCount - 1], 0, LIBRARY_DATA_COLLECTION_NAME);
	data.collectionCount--;
	unsigned char lowerMask = (unsigned char)((1U << index) - 1U);
	unsigned char upperMask = (unsigned char)~((1U << (index + 1)) - 1U);
	for (int i = 0; i < data.membershipCount; ) {
		unsigned char mask = data.memberships[i].mask;
		unsigned char shifted = (unsigned char)((mask & lowerMask) | ((mask & upperMask) >> 1));
		data.memberships[i].mask = shifted;
		if (!shifted) {
			for (int j = i; j < data.membershipCount - 1; j++) data.memberships[j] = data.memberships[j + 1];
			memset(&data.memberships[data.membershipCount - 1], 0, sizeof(library_membership));
			data.membershipCount--;
		} else {
			i++;
		}
	}
	if (libraryDataSave()) return true;
	libraryDataLoad();
	return false;
}

bool libraryDataSetMembership(const char* romFilename, int collectionIndex, bool assigned) {
	if (!dataLoaded) libraryDataLoad();
	if (!validText(romFilename, LIBRARY_DATA_ROM_NAME, false) ||
		collectionIndex < 0 || collectionIndex >= data.collectionCount) return false;
	int index = -1;
	for (int i = 0; i < data.membershipCount; i++) {
		if (!strcmp(data.memberships[i].filename, romFilename)) { index = i; break; }
	}
	if (assigned && index < 0 && data.membershipCount >= LIBRARY_DATA_MAX_MEMBERSHIPS) return false;
	if (index < 0 && !assigned) return true;
	if (index >= 0) {
		unsigned char existingBit = (unsigned char)(1U << collectionIndex);
		if (((data.memberships[index].mask & existingBit) != 0) == assigned) return true;
	}
	if (index < 0 && assigned) {
		index = data.membershipCount++;
		memset(&data.memberships[index], 0, sizeof(library_membership));
		strncpy(data.memberships[index].filename, romFilename, LIBRARY_DATA_ROM_NAME - 1);
	}
	if (index >= 0) {
		unsigned char bit = (unsigned char)(1U << collectionIndex);
		if (assigned) data.memberships[index].mask |= bit;
		else data.memberships[index].mask &= (unsigned char)~bit;
		if (!data.memberships[index].mask) {
			for (int i = index; i < data.membershipCount - 1; i++) data.memberships[i] = data.memberships[i + 1];
			memset(&data.memberships[data.membershipCount - 1], 0, sizeof(library_membership));
			data.membershipCount--;
		}
	}
	if (libraryDataSave()) return true;
	libraryDataLoad();
	return false;
}
