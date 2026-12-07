#include "../src/savestate_catalog.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <vector>
#include <stdlib.h>

#undef assert
#define assert(expression) do { if (!(expression)) return __LINE__; } while (0)

static void refreshHeaderCRC(std::vector<unsigned char>& file) {
	unsigned int crc = 0xFFFFFFFFu;
	for (unsigned int i = 0; i < 52; i++) {
		crc ^= file[i];
		for (int bit = 0; bit < 8; bit++)
			crc = (crc >> 1) ^ ((crc & 1) ? 0xEDB88320u : 0u);
	}
	crc ^= 0xFFFFFFFFu;
	file[52] = (unsigned char)crc;
	file[53] = (unsigned char)(crc >> 8);
	file[54] = (unsigned char)(crc >> 16);
	file[55] = (unsigned char)(crc >> 24);
}

int main() {
	save_backup_catalog catalog;
	saveCatalogInit(&catalog, "Pokemon.gbc");
	puts("stage 1: init"); fflush(stdout);
	assert(catalog.count == 0);
	assert(saveCatalogAdd(&catalog, "Before gym 3", "PKMN001.PGS", 1700000000u, 32768));
	assert(saveCatalogAdd(&catalog, "Rare catch", "PKMN002.PGS", 1700001000u, 32768));
	assert(!saveCatalogAdd(&catalog, "Before gym 3", "PKMN003.PGS", 0, 32768));
	assert(!saveCatalogAdd(&catalog, "Duplicate file", "PKMN001.PGS", 0, 32768));
	assert(!saveCatalogAdd(&catalog, "../bad", "PKMN003.PGS", 0, 32768));
	assert(!saveCatalogRename(&catalog, "Before gym 3", "Rare catch"));
	assert(saveCatalogRename(&catalog, "Before gym 3", "Before tower"));
	assert(!saveCatalogRename(&catalog, "Missing", "New name"));
	puts("stage 2: catalogue edits"); fflush(stdout);

	unsigned char encoded[SAVE_CATALOG_MAX_FILE_SIZE];
	unsigned int encodedSize = 0;
	assert(saveCatalogEncode(&catalog, encoded, sizeof(encoded), &encodedSize));
	assert(encodedSize == SAVE_CATALOG_HEADER_SIZE + 2 * SAVE_CATALOG_RECORD_SIZE);
	puts("stage 3: encode"); fflush(stdout);

	save_backup_catalog decoded;
	assert(saveCatalogDecode(encoded, encodedSize, "Pokemon.gbc", &decoded));
	assert(decoded.count == 2);
	assert(strcmp(decoded.romFilename, "Pokemon.gbc") == 0);
	assert(strcmp(decoded.entries[0].name, "Before tower") == 0);
	assert(strcmp(decoded.entries[1].name, "Rare catch") == 0);
	assert(decoded.entries[0].timestamp == 1700000000u);
	assert(decoded.entries[1].payloadSize == 32768u);
	puts("stage 4: decode"); fflush(stdout);

	assert(!saveCatalogDecode(encoded, encodedSize, "Other.gbc", &decoded));
	assert(!saveCatalogDecode(encoded, encodedSize - 1, "Pokemon.gbc", &decoded));
	assert(!saveCatalogEncode(&catalog, encoded, 10, &encodedSize));
	puts("stage 5: mismatch and capacity checks"); fflush(stdout);
	// The rejected short-buffer encode clears outputSize, so rebuild the valid
	// fixture before the corruption cases below.
	assert(saveCatalogEncode(&catalog, encoded, sizeof(encoded), &encodedSize));

	std::vector<unsigned char> corrupt(encoded, encoded + encodedSize);
	corrupt[0] = 'X';
	assert(!saveCatalogDecode(&corrupt[0], (unsigned int)corrupt.size(), "Pokemon.gbc", &decoded));

	corrupt.assign(encoded, encoded + encodedSize);
	corrupt[52] ^= 0x01;
	assert(!saveCatalogDecode(&corrupt[0], (unsigned int)corrupt.size(), "Pokemon.gbc", &decoded));

	corrupt.assign(encoded, encoded + encodedSize);
	corrupt[SAVE_CATALOG_HEADER_SIZE + 48] ^= 0x01;
	assert(!saveCatalogDecode(&corrupt[0], (unsigned int)corrupt.size(), "Pokemon.gbc", &decoded));

	corrupt.assign(encoded, encoded + encodedSize);
	corrupt[4] = 0xFF;
	refreshHeaderCRC(corrupt);
	assert(!saveCatalogDecode(&corrupt[0], (unsigned int)corrupt.size(), "Pokemon.gbc", &decoded));
	puts("stage 6: corrupt data checks"); fflush(stdout);

	assert(saveCatalogRemove(&catalog, "Before tower"));
	assert(catalog.count == 1);
	assert(saveCatalogRemove(&catalog, "Rare catch"));
	assert(catalog.count == 0);
	puts("stage 7: remove"); fflush(stdout);
	assert(!saveCatalogRemove(&catalog, "Rare catch"));

	for (int i = 0; i < SAVE_CATALOG_MAX_BACKUPS; i++) {
		char name[16], filename[32];
		sprintf(name, "Backup %d", i + 1);
		sprintf(filename, "BACKUP%02d.PGS", i + 1);
		assert(saveCatalogAdd(&catalog, name, filename, 0, 1024));
	}
	assert(catalog.count == SAVE_CATALOG_MAX_BACKUPS);
	puts("stage 8: fill capacity"); fflush(stdout);
	assert(!saveCatalogAdd(&catalog, "One too many", "BACKUP09.PGS", 0, 1024));
	assert(saveCatalogEncode(&catalog, encoded, sizeof(encoded), &encodedSize));
	assert(saveCatalogDecode(encoded, encodedSize, "Pokemon.gbc", &decoded));
	assert(decoded.count == SAVE_CATALOG_MAX_BACKUPS);
	puts("stage 9: full catalogue round trip"); fflush(stdout);

	puts("Save-state catalogue tests passed.");
	return 0;
}
