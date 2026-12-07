#include "savestate_catalog.h"

static unsigned int catalogCRC32(const unsigned char* data, unsigned int length) {
	unsigned int crc = 0xFFFFFFFFu;
	for (unsigned int i = 0; i < length; i++) {
		crc ^= data[i];
		for (int bit = 0; bit < 8; bit++)
			crc = (crc >> 1) ^ ((crc & 1) ? 0xEDB88320u : 0u);
	}
	return crc ^ 0xFFFFFFFFu;
}

static void catalogWrite16(unsigned char* out, unsigned short value) {
	out[0] = (unsigned char)value;
	out[1] = (unsigned char)(value >> 8);
}

static void catalogWrite32(unsigned char* out, unsigned int value) {
	out[0] = (unsigned char)value;
	out[1] = (unsigned char)(value >> 8);
	out[2] = (unsigned char)(value >> 16);
	out[3] = (unsigned char)(value >> 24);
}

static unsigned short catalogRead16(const unsigned char* in) {
	return (unsigned short)(in[0] | ((unsigned short)in[1] << 8));
}

static unsigned int catalogRead32(const unsigned char* in) {
	return (unsigned int)in[0] | ((unsigned int)in[1] << 8) |
		((unsigned int)in[2] << 16) | ((unsigned int)in[3] << 24);
}

static bool safeCatalogText(const char* value, unsigned int capacity, bool filename) {
	if (!value || !value[0]) return false;
	unsigned int length = 0;
	while (length < capacity && value[length]) {
		unsigned char ch = (unsigned char)value[length];
		bool allowed = (ch >= 'A' && ch <= 'Z') ||
			(ch >= 'a' && ch <= 'z') || (ch >= '0' && ch <= '9') ||
			ch == ' ' || ch == '_' || ch == '-';
		if (filename && ch == '.') allowed = true;
		if (!allowed || (filename && ch == ' ')) return false;
		length++;
	}
	return length > 0 && length < capacity;
}

static bool storedCatalogText(const unsigned char* value, unsigned int capacity, bool filename) {
	bool terminated = false;
	for (unsigned int i = 0; i < capacity; i++) {
		if (!value[i]) {
			terminated = true;
			for (unsigned int j = i + 1; j < capacity; j++)
				if (value[j]) return false;
			break;
		}
		unsigned char ch = value[i];
		bool allowed = (ch >= 'A' && ch <= 'Z') ||
			(ch >= 'a' && ch <= 'z') || (ch >= '0' && ch <= '9') ||
			ch == ' ' || ch == '_' || ch == '-';
		if (filename && ch == '.') allowed = true;
		if (!allowed || (filename && ch == ' ')) return false;
	}
	return terminated && value[0] != 0;
}

static bool sameText(const char* left, const char* right) {
	if (!left || !right) return false;
	unsigned int i = 0;
	while (left[i] && right[i] && left[i] == right[i]) i++;
	return left[i] == right[i];
}

static bool catalogHasName(const save_backup_catalog* catalog, const char* name, int exceptIndex) {
	for (int i = 0; i < SAVE_CATALOG_MAX_BACKUPS; i++)
		if (i != exceptIndex && catalog->entries[i].used &&
			sameText(catalog->entries[i].name, name)) return true;
	return false;
}

static bool catalogHasFilename(const save_backup_catalog* catalog, const char* filename, int exceptIndex) {
	for (int i = 0; i < SAVE_CATALOG_MAX_BACKUPS; i++)
		if (i != exceptIndex && catalog->entries[i].used &&
			sameText(catalog->entries[i].filename, filename)) return true;
	return false;
}

void saveCatalogInit(save_backup_catalog* catalog, const char* romFilename) {
	if (!catalog) return;
	for (unsigned int i = 0; i < sizeof(*catalog); i++)
		((unsigned char*)catalog)[i] = 0;
	if (safeCatalogText(romFilename, SAVE_CATALOG_FILENAME_SIZE, true)) {
		unsigned int i = 0;
		while (romFilename[i]) { catalog->romFilename[i] = romFilename[i]; i++; }
	}
}

bool saveCatalogAdd(save_backup_catalog* catalog, const char* name,
	const char* filename, unsigned int timestamp, unsigned int payloadSize) {
	if (!catalog || !safeCatalogText(catalog->romFilename, SAVE_CATALOG_FILENAME_SIZE, true) ||
		!safeCatalogText(name, SAVE_CATALOG_NAME_SIZE, false) ||
		!safeCatalogText(filename, SAVE_CATALOG_FILENAME_SIZE, true) ||
		!payloadSize || catalog->count >= SAVE_CATALOG_MAX_BACKUPS ||
		catalogHasName(catalog, name, -1) || catalogHasFilename(catalog, filename, -1))
		return false;

	for (int i = 0; i < SAVE_CATALOG_MAX_BACKUPS; i++) {
		if (catalog->entries[i].used) continue;
		save_catalog_entry& entry = catalog->entries[i];
		for (unsigned int j = 0; name[j]; j++) entry.name[j] = name[j];
		for (unsigned int j = 0; filename[j]; j++) entry.filename[j] = filename[j];
		entry.timestamp = timestamp;
		entry.payloadSize = payloadSize;
		entry.used = 1;
		catalog->count++;
		return true;
	}
	return false;
}

bool saveCatalogRename(save_backup_catalog* catalog, const char* oldName,
	const char* newName) {
	if (!catalog || !safeCatalogText(newName, SAVE_CATALOG_NAME_SIZE, false)) return false;
	for (int i = 0; i < SAVE_CATALOG_MAX_BACKUPS; i++) {
		save_catalog_entry& entry = catalog->entries[i];
		if (!entry.used || !sameText(entry.name, oldName)) continue;
		if (catalogHasName(catalog, newName, i)) return false;
		for (unsigned int j = 0; j < SAVE_CATALOG_NAME_SIZE; j++) entry.name[j] = 0;
		for (unsigned int j = 0; newName[j]; j++) entry.name[j] = newName[j];
		return true;
	}
	return false;
}

bool saveCatalogRemove(save_backup_catalog* catalog, const char* name) {
	if (!catalog) return false;
	for (int i = 0; i < SAVE_CATALOG_MAX_BACKUPS; i++) {
		save_catalog_entry& entry = catalog->entries[i];
		if (!entry.used || !sameText(entry.name, name)) continue;
		for (unsigned int j = 0; j < sizeof(entry); j++)
			((unsigned char*)&entry)[j] = 0;
		catalog->count--;
		return true;
	}
	return false;
}

bool saveCatalogEncode(const save_backup_catalog* catalog,
	unsigned char* output, unsigned int outputCapacity, unsigned int* outputSize) {
	if (outputSize) *outputSize = 0;
	if (!catalog || !output || !outputSize || catalog->count > SAVE_CATALOG_MAX_BACKUPS ||
		!safeCatalogText(catalog->romFilename, SAVE_CATALOG_FILENAME_SIZE, true))
		return false;

	unsigned int actualCount = 0;
	for (int i = 0; i < SAVE_CATALOG_MAX_BACKUPS; i++) {
		const save_catalog_entry& entry = catalog->entries[i];
		if (!entry.used) continue;
		actualCount++;
		if (!safeCatalogText(entry.name, SAVE_CATALOG_NAME_SIZE, false) ||
			!safeCatalogText(entry.filename, SAVE_CATALOG_FILENAME_SIZE, true) ||
			!entry.payloadSize || catalogHasName(catalog, entry.name, i) ||
			catalogHasFilename(catalog, entry.filename, i)) return false;
	}
	if (actualCount != catalog->count) return false;

	unsigned int payloadSize = actualCount * SAVE_CATALOG_RECORD_SIZE;
	unsigned int totalSize = SAVE_CATALOG_HEADER_SIZE + payloadSize;
	if (outputCapacity < totalSize) return false;
	for (unsigned int i = 0; i < totalSize; i++) output[i] = 0;

	output[0] = 'P'; output[1] = 'G'; output[2] = 'B'; output[3] = 'I';
	catalogWrite16(output + 4, SAVE_CATALOG_VERSION);
	catalogWrite16(output + 6, SAVE_CATALOG_HEADER_SIZE);
	catalogWrite32(output + 8, payloadSize);
	for (unsigned int i = 0; catalog->romFilename[i]; i++) output[16 + i] = (unsigned char)catalog->romFilename[i];
	output[48] = catalog->count;

	unsigned int record = 0;
	for (int i = 0; i < SAVE_CATALOG_MAX_BACKUPS; i++) {
		const save_catalog_entry& entry = catalog->entries[i];
		if (!entry.used) continue;
		unsigned char* target = output + SAVE_CATALOG_HEADER_SIZE + record * SAVE_CATALOG_RECORD_SIZE;
		for (unsigned int j = 0; entry.name[j]; j++) target[j] = (unsigned char)entry.name[j];
		for (unsigned int j = 0; entry.filename[j]; j++) target[16 + j] = (unsigned char)entry.filename[j];
		catalogWrite32(target + 48, entry.timestamp);
		catalogWrite32(target + 52, entry.payloadSize);
		record++;
	}
	catalogWrite32(output + 12, catalogCRC32(output + SAVE_CATALOG_HEADER_SIZE, payloadSize));
	catalogWrite32(output + 52, catalogCRC32(output, 52));
	*outputSize = totalSize;
	return true;
}

bool saveCatalogDecode(const unsigned char* input, unsigned int inputSize,
	const char* expectedRomFilename, save_backup_catalog* catalog) {
	if (!input || !catalog || !safeCatalogText(expectedRomFilename, SAVE_CATALOG_FILENAME_SIZE, true) ||
		inputSize < SAVE_CATALOG_HEADER_SIZE || inputSize > SAVE_CATALOG_MAX_FILE_SIZE)
		return false;
	if (input[0] != 'P' || input[1] != 'G' || input[2] != 'B' || input[3] != 'I' ||
		catalogRead16(input + 4) != SAVE_CATALOG_VERSION ||
		catalogRead16(input + 6) != SAVE_CATALOG_HEADER_SIZE ||
		input[49] || input[50] || input[51] ||
		catalogRead32(input + 52) != catalogCRC32(input, 52) ||
		!storedCatalogText(input + 16, SAVE_CATALOG_FILENAME_SIZE, true))
		return false;

	unsigned int payloadSize = catalogRead32(input + 8);
	unsigned int count = input[48];
	if (count > SAVE_CATALOG_MAX_BACKUPS ||
		payloadSize != count * SAVE_CATALOG_RECORD_SIZE ||
		inputSize != SAVE_CATALOG_HEADER_SIZE + payloadSize ||
		catalogRead32(input + 12) != catalogCRC32(input + SAVE_CATALOG_HEADER_SIZE, payloadSize))
		return false;

	unsigned int expectedLength = 0;
	while (expectedLength < SAVE_CATALOG_FILENAME_SIZE && expectedRomFilename[expectedLength])
		expectedLength++;
	if (expectedLength == 0 || expectedLength >= SAVE_CATALOG_FILENAME_SIZE) return false;
	for (unsigned int i = 0; i < SAVE_CATALOG_FILENAME_SIZE; i++) {
		unsigned char expected = i < expectedLength ? (unsigned char)expectedRomFilename[i] : 0;
		if (input[16 + i] != expected) return false;
	}

	save_backup_catalog decoded;
	saveCatalogInit(&decoded, expectedRomFilename);
	for (unsigned int i = 0; i < count; i++) {
		const unsigned char* record = input + SAVE_CATALOG_HEADER_SIZE + i * SAVE_CATALOG_RECORD_SIZE;
		if (!storedCatalogText(record, SAVE_CATALOG_NAME_SIZE, false) ||
			!storedCatalogText(record + 16, SAVE_CATALOG_FILENAME_SIZE, true))
			return false;
		char name[SAVE_CATALOG_NAME_SIZE];
		char filename[SAVE_CATALOG_FILENAME_SIZE];
		for (unsigned int j = 0; j < sizeof(name); j++) name[j] = (char)record[j];
		for (unsigned int j = 0; j < sizeof(filename); j++) filename[j] = (char)record[16 + j];
		if (!saveCatalogAdd(&decoded, name, filename, catalogRead32(record + 48),
			catalogRead32(record + 52))) return false;
	}
	*catalog = decoded;
	return true;
}
