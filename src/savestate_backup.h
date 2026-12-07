#pragma once

// Portable v1 backup container. This header intentionally has no calculator
// or emulator dependencies so the parser can be tested on a desktop host.
#define SAVE_BACKUP_HEADER_SIZE 72
#define SAVE_BACKUP_VERSION 1
#define SAVE_BACKUP_MAX_PAYLOAD_SIZE 0x20000

bool saveBackupBuildHeader(unsigned char* header,
	const unsigned char* payload, unsigned int payloadSize,
	const char* romFilename, const char* backupName,
	unsigned char romChecksum0, unsigned char romChecksum1);

bool saveBackupValidate(const unsigned char* fileData, unsigned int fileSize,
	const char* expectedRomFilename,
	unsigned char expectedChecksum0, unsigned char expectedChecksum1,
	const unsigned char** payloadOut, unsigned int* payloadSizeOut);
