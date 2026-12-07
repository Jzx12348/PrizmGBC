#include "../src/savestate_backup.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <vector>

static void refreshHeaderCRC(std::vector<unsigned char>& file) {
	unsigned int crc = 0xFFFFFFFFu;
	for (unsigned int i = 0; i < 68; i++) {
		crc ^= file[i];
		for (int bit = 0; bit < 8; bit++)
			crc = (crc >> 1) ^ ((crc & 1) ? 0xEDB88320u : 0u);
	}
	crc ^= 0xFFFFFFFFu;
	file[68] = (unsigned char)crc;
	file[69] = (unsigned char)(crc >> 8);
	file[70] = (unsigned char)(crc >> 16);
	file[71] = (unsigned char)(crc >> 24);
}

int main() {
	std::vector<unsigned char> payload(4096);
	for (unsigned int i = 0; i < payload.size(); i++)
		payload[i] = (unsigned char)((i * 37u) & 0xFF);

	unsigned char header[SAVE_BACKUP_HEADER_SIZE];
	assert(saveBackupBuildHeader(header, &payload[0], (unsigned int)payload.size(),
		"Pokemon.gbc", "Before gym 3", 0x42, 0x17));

	std::vector<unsigned char> file(header, header + SAVE_BACKUP_HEADER_SIZE);
	file.insert(file.end(), payload.begin(), payload.end());

	const unsigned char* decoded = 0;
	unsigned int decodedSize = 0;
	assert(saveBackupValidate(&file[0], (unsigned int)file.size(),
		"Pokemon.gbc", 0x42, 0x17, &decoded, &decodedSize));
	assert(decodedSize == payload.size());
	assert(memcmp(decoded, &payload[0], payload.size()) == 0);

	assert(!saveBackupValidate(&file[0], (unsigned int)file.size(),
		"Other.gbc", 0x42, 0x17, &decoded, &decodedSize));
	assert(!saveBackupValidate(&file[0], (unsigned int)file.size(),
		"Pokemon.gbc", 0x00, 0x17, &decoded, &decodedSize));
	assert(!saveBackupValidate(&file[0], (unsigned int)file.size() - 1,
		"Pokemon.gbc", 0x42, 0x17, &decoded, &decodedSize));

	std::vector<unsigned char> corrupt = file;
	corrupt[0] = 'X';
	assert(!saveBackupValidate(&corrupt[0], (unsigned int)corrupt.size(),
		"Pokemon.gbc", 0x42, 0x17, &decoded, &decodedSize));

	corrupt = file;
	corrupt[4] = 0xFF;
	refreshHeaderCRC(corrupt);
	assert(!saveBackupValidate(&corrupt[0], (unsigned int)corrupt.size(),
		"Pokemon.gbc", 0x42, 0x17, &decoded, &decodedSize));

	corrupt = file;
	corrupt[24] ^= 0x01;
	assert(!saveBackupValidate(&corrupt[0], (unsigned int)corrupt.size(),
		"Pokemon.gbc", 0x42, 0x17, &decoded, &decodedSize));

	corrupt = file;
	corrupt[52] = '/';
	refreshHeaderCRC(corrupt);
	assert(!saveBackupValidate(&corrupt[0], (unsigned int)corrupt.size(),
		"Pokemon.gbc", 0x42, 0x17, &decoded, &decodedSize));

	corrupt = file;
	corrupt.back() ^= 0x80;
	assert(!saveBackupValidate(&corrupt[0], (unsigned int)corrupt.size(),
		"Pokemon.gbc", 0x42, 0x17, &decoded, &decodedSize));

	assert(!saveBackupBuildHeader(header, &payload[0], (unsigned int)payload.size(),
		"Pokemon.gbc", "../bad", 0x42, 0x17));
	const unsigned char crcVector[] = { '1', '2', '3', '4', '5', '6', '7', '8', '9' };
	assert(saveBackupBuildHeader(header, crcVector, sizeof(crcVector), "crc.gb", "CRC vector", 1, 2));
	assert(header[12] == 0x26 && header[13] == 0x39 && header[14] == 0xF4 && header[15] == 0xCB);

	assert(!saveBackupBuildHeader(header, &payload[0], SAVE_BACKUP_MAX_PAYLOAD_SIZE + 1,
		"Pokemon.gbc", "Too large", 0x42, 0x17));

	std::vector<unsigned char> shortFile(SAVE_BACKUP_HEADER_SIZE - 1, 0);
	assert(!saveBackupValidate(&shortFile[0], (unsigned int)shortFile.size(),
		"Pokemon.gbc", 0x42, 0x17, &decoded, &decodedSize));

	puts("Save-state backup container tests passed.");
	return 0;
}
