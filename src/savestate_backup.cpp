#include "savestate_backup.h"

static unsigned int backupCRC32(const unsigned char* data, unsigned int length) {
	unsigned int crc = 0xFFFFFFFFu;
	for (unsigned int i = 0; i < length; i++) {
		crc ^= data[i];
		for (int bit = 0; bit < 8; bit++)
			crc = (crc >> 1) ^ ((crc & 1) ? 0xEDB88320u : 0u);
	}
	return crc ^ 0xFFFFFFFFu;
}

static void write16(unsigned char* out, unsigned short value) {
	out[0] = (unsigned char)(value & 0xFF);
	out[1] = (unsigned char)(value >> 8);
}

static void write32(unsigned char* out, unsigned int value) {
	out[0] = (unsigned char)(value & 0xFF);
	out[1] = (unsigned char)((value >> 8) & 0xFF);
	out[2] = (unsigned char)((value >> 16) & 0xFF);
	out[3] = (unsigned char)(value >> 24);
}

static unsigned short read16(const unsigned char* in) {
	return (unsigned short)(in[0] | ((unsigned short)in[1] << 8));
}

static unsigned int read32(const unsigned char* in) {
	return (unsigned int)in[0] |
		((unsigned int)in[1] << 8) |
		((unsigned int)in[2] << 16) |
		((unsigned int)in[3] << 24);
}

static bool validTextField(const char* value, unsigned int capacity) {
	if (!value || !value[0]) return false;
	unsigned int length = 0;
	while (length < capacity && value[length]) {
		unsigned char ch = (unsigned char)value[length];
		if (ch < 32 || ch > 126 || ch == '/' || ch == '\\') return false;
		length++;
	}
	return length > 0 && length < capacity;
}

static bool validStoredText(const unsigned char* value, unsigned int capacity) {
	bool terminated = false;
	for (unsigned int i = 0; i < capacity; i++) {
		if (!value[i]) {
			terminated = true;
			for (unsigned int j = i + 1; j < capacity; j++)
				if (value[j]) return false;
			break;
		}
		if (value[i] < 32 || value[i] > 126 || value[i] == '/' || value[i] == '\\')
			return false;
	}
	return terminated;
}

bool saveBackupBuildHeader(unsigned char* header,
	const unsigned char* payload, unsigned int payloadSize,
	const char* romFilename, const char* backupName,
	unsigned char romChecksum0, unsigned char romChecksum1) {
	if (!header || !payload || payloadSize == 0 ||
		payloadSize > SAVE_BACKUP_MAX_PAYLOAD_SIZE ||
		!validTextField(romFilename, 32) || !validTextField(backupName, 16))
		return false;

	for (unsigned int i = 0; i < SAVE_BACKUP_HEADER_SIZE; i++) header[i] = 0;
	header[0] = 'P'; header[1] = 'G'; header[2] = 'S'; header[3] = 'B';
	write16(header + 4, SAVE_BACKUP_VERSION);
	write16(header + 6, SAVE_BACKUP_HEADER_SIZE);
	write32(header + 8, payloadSize);
	write32(header + 12, backupCRC32(payload, payloadSize));
	header[16] = romChecksum0;
	header[17] = romChecksum1;

	unsigned int romLength = 0;
	while (romFilename[romLength]) romLength++;
	for (unsigned int i = 0; i < romLength; i++) header[20 + i] = (unsigned char)romFilename[i];

	unsigned int nameLength = 0;
	while (backupName[nameLength]) nameLength++;
	for (unsigned int i = 0; i < nameLength; i++) header[52 + i] = (unsigned char)backupName[i];

	write32(header + 68, backupCRC32(header, 68));
	return true;
}

bool saveBackupValidate(const unsigned char* fileData, unsigned int fileSize,
	const char* expectedRomFilename,
	unsigned char expectedChecksum0, unsigned char expectedChecksum1,
	const unsigned char** payloadOut, unsigned int* payloadSizeOut) {
	if (payloadOut) *payloadOut = 0;
	if (payloadSizeOut) *payloadSizeOut = 0;
	if (!fileData || !expectedRomFilename || !payloadOut || !payloadSizeOut ||
		fileSize < SAVE_BACKUP_HEADER_SIZE)
		return false;

	const unsigned char* header = fileData;
	if (header[0] != 'P' || header[1] != 'G' || header[2] != 'S' || header[3] != 'B')
		return false;
	if (read16(header + 4) != SAVE_BACKUP_VERSION ||
		read16(header + 6) != SAVE_BACKUP_HEADER_SIZE)
		return false;

	unsigned int payloadSize = read32(header + 8);
	if (!payloadSize || payloadSize > SAVE_BACKUP_MAX_PAYLOAD_SIZE ||
		fileSize != SAVE_BACKUP_HEADER_SIZE + payloadSize)
		return false;

	if (read32(header + 68) != backupCRC32(header, 68)) return false;
	if (!header[20] || !header[52] || !validStoredText(header + 20, 32) || !validStoredText(header + 52, 16))
		return false;

	unsigned int expectedLength = 0;
	while (expectedLength < 32 && expectedRomFilename[expectedLength]) expectedLength++;
	if (expectedLength == 0 || expectedLength >= 32) return false;
	for (unsigned int i = 0; i < 32; i++) {
		unsigned char expected = i < expectedLength ? (unsigned char)expectedRomFilename[i] : 0;
		if (header[20 + i] != expected) return false;
	}

	if (header[16] != expectedChecksum0 || header[17] != expectedChecksum1)
		return false;

	const unsigned char* payload = fileData + SAVE_BACKUP_HEADER_SIZE;
	if (read32(header + 12) != backupCRC32(payload, payloadSize)) return false;

	*payloadOut = payload;
	*payloadSizeOut = payloadSize;
	return true;
}
