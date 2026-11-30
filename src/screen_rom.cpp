
#include "platform.h"
#include "screen_rom.h"
#include "rom.h"
#include "library_data.h"

typedef struct
{
	unsigned short id, type;
	unsigned long fsize, dsize;
	unsigned int property;
	unsigned long address;
} file_type_t;

static void FindFiles(const char* path, foundFile* toArray, int& numFound) {
	unsigned short filter[0x100], found[0x100];
	int ret, handle = -1;
	file_type_t info; // See Bfile_FindFirst for the definition of this struct

	Bfile_StrToName_ncpy(filter, path, 0x50); // Overkill

	ret = Bfile_FindFirst((const char*)filter, &handle, (char*)found, &info);

	// Always close a valid search handle, including when no files match.
	// Repeated library scans must not leak calculator file-search handles.
	while (ret == 0 && numFound < 64) {
		Bfile_NameToStr_ncpy(toArray[numFound++].path, found, 32);
		ret = Bfile_FindNext(handle, (char*)found, (char*)&info);
	}

	if (handle >= 0) Bfile_FindClose(handle);
}


static const char* cartridgeTypeName(unsigned char type) {
	switch (type) {
		case 0x00: return "ROM ONLY";
		case 0x01: return "MBC1";
		case 0x02: return "MBC1 + RAM";
		case 0x03: return "MBC1 + RAM + BATTERY";
		case 0x05: return "MBC2";
		case 0x06: return "MBC2 + BATTERY";
		case 0x08: return "ROM + RAM";
		case 0x09: return "ROM + RAM + BATTERY";
		case 0x0F: return "MBC3 + TIMER + BATTERY";
		case 0x10: return "MBC3 + TIMER + RAM";
		case 0x11: return "MBC3";
		case 0x12: return "MBC3 + RAM";
		case 0x13: return "MBC3 + RAM + BATTERY";
		case 0x19: return "MBC5";
		case 0x1A: return "MBC5 + RAM";
		case 0x1B: return "MBC5 + RAM + BATTERY";
		case 0x1C: return "MBC5 + RUMBLE";
		case 0x1D: return "MBC5 + RUMBLE + RAM";
		case 0x1E: return "MBC5 + RUMBLE + RAM + BATTERY";
		case 0x22: return "MBC7 + SENSOR";
		case 0xFC: return "POCKET CAMERA";
		case 0xFD: return "BANDAI TAMA5";
		case 0xFE: return "HuC3";
		case 0xFF: return "HuC1 + RAM + BATTERY";
		default: return "OTHER / UNKNOWN";
	}
}

static const char* romSizeName(unsigned char code) {
	static char label[20];
	if (code <= 8) {
		sprintf(label, "%lu KB", (unsigned long)(32UL << code));
		return label;
	}
	if (code == 0x52) return "1152 KB";
	if (code == 0x53) return "1280 KB";
	if (code == 0x54) return "1536 KB";
	return "UNKNOWN";
}

static const char* ramSizeName(unsigned char code) {
	switch (code) {
		case 0: return "NONE";
		case 1: return "2 KB";
		case 2: return "8 KB";
		case 3: return "32 KB";
		case 4: return "128 KB";
		case 5: return "64 KB";
		default: return "UNKNOWN";
	}
}

static bool hasFileExtension(const char* filename, const char* extension);

static bool readGameHeader(const char* filename, unsigned char* header, int& fileSize) {
	char path[64];
	unsigned short pFile[256];
	strcpy(path, "\\\\fls0\\");
	strcat(path, filename);
	Bfile_StrToName_ncpy(pFile, (const char*)path, strlen(path) + 2);
	int handle = Bfile_OpenFile_OS(pFile, READ, 0);
	if (handle < 0) return false;
	fileSize = Bfile_GetFileSize_OS(handle);
	if (fileSize < 0x150) {
		// GBZ containers retain the original 0x180-byte ROM header at offset 0.
		// The cartridge metadata is therefore safe to read before the page table.
		Bfile_CloseFile_OS(handle);
		return false;
	}
	int bytesRead = Bfile_ReadFile_OS(handle, header, 0x150, 0);
	Bfile_CloseFile_OS(handle);
	return bytesRead == 0x150;
}

void screen_rom::printFitted(int x, int y, const char* value, int maxWidth, bool selected, unsigned short color) {
	if (!value) return;
	char fitted[40];
	int length = strlen(value);
	if (length >= (int)sizeof(fitted)) length = sizeof(fitted) - 1;
	memcpy(fitted, value, length);
	fitted[length] = 0;

	if (PrintWidth(fitted) > maxWidth) {
		int prefix = length > 3 ? length - 3 : 0;
		bool fits = false;
		while (prefix > 0) {
			fitted[prefix] = '.';
			fitted[prefix + 1] = '.';
			fitted[prefix + 2] = '.';
			fitted[prefix + 3] = 0;
			if (PrintWidth(fitted) <= maxWidth) {
				fits = true;
				break;
			}
			prefix--;
		}
		if (!fits) fitted[0] = 0;
	}
	Print(x, y, fitted, selected, color);
}

static bool containsInsensitive(const char* text, const char* query) {
	if (!text || !query || !query[0]) return true;
	for (const char* start = text; *start; start++) {
		const char* a = start;
		const char* b = query;
		while (*a && *b) {
			char left = *a++;
			char right = *b++;
			if (left >= 'A' && left <= 'Z') left = (char)(left - 'A' + 'a');
			if (right >= 'A' && right <= 'Z') right = (char)(right - 'A' + 'a');
			if (left != right) break;
		}
		if (!*b) return true;
	}
	return false;
}

static int findFavorite(const char* filename) {
	int count = emulator.settings.favoriteCount;
	if (count > 8) count = 8;
	for (int i = 0; i < count; i++) {
		if (!strcmp(emulator.settings.favoriteRoms[i], filename)) return i;
	}
	return -1;
}

static int findRecent(const char* filename) {
	int count = emulator.settings.recentCount;
	if (count > 5) count = 5;
	for (int i = 0; i < count; i++) {
		if (!strcmp(emulator.settings.recentRoms[i], filename)) return i;
	}
	return -1;
}

static unsigned int findPlaytime(const char* filename) {
	int count = emulator.settings.playtimeCount;
	if (count > 16) count = 16;
	for (int i = 0; i < count; i++) {
		if (!strcmp(emulator.settings.playtimeRoms[i], filename)) {
			return emulator.settings.playtimeSeconds[i];
		}
	}
	return 0;
}

static int compareNames(const char* left, const char* right) {
	while (*left && *right) {
		char a = *left++;
		char b = *right++;
		if (a >= 'A' && a <= 'Z') a = (char)(a - 'A' + 'a');
		if (b >= 'A' && b <= 'Z') b = (char)(b - 'A' + 'a');
		if (a != b) return a < b ? -1 : 1;
	}
	if (*left) return 1;
	if (*right) return -1;
	return 0;
}

static bool hasFileExtension(const char* filename, const char* extension) {
	if (!filename || !extension) return false;
	const char* dot = strrchr(filename, '.');
	if (!dot) return false;
	while (*dot && *extension) {
		char a = *dot++;
		char b = *extension++;
		if (a >= 'A' && a <= 'Z') a = (char)(a - 'A' + 'a');
		if (b >= 'A' && b <= 'Z') b = (char)(b - 'A' + 'a');
		if (a != b) return false;
	}
	return *dot == 0 && *extension == 0;
}

static int librarySortRank(const char* filename, unsigned char mode) {
	switch (mode) {
		case 1: {
			int rank = findRecent(filename);
			return rank < 0 ? 100 : rank;
		}
		case 2:
			return findFavorite(filename) >= 0 ? 0 : 1;
		case 3:
			return (int)findPlaytime(filename);
		case 5:
			return (int)findPlaytime(filename);
		case 6:
			return findPlaytime(filename) == 0 ? 0 : 1;
		default:
			return 0;
	}
}

void screen_rom::sortFiles() {
	unsigned char mode = emulator.settings.sortMode;
	if (mode > 6) mode = 0;

	// Compute dynamic ranks once per ROM instead of repeating playtime and
	// favourite lookups inside every insertion-sort comparison.
	int ranks[64];
	for (int i = 0; i < numFiles; i++) ranks[i] = librarySortRank(files[i].path, mode);

	for (int i = 1; i < numFiles; i++) {
		foundFile current = files[i];
		int currentRank = ranks[i];
		int j = i - 1;

		while (j >= 0) {
			int previousRank = ranks[j];
			bool before = false;

			if (mode == 3) {
				before = currentRank > previousRank; // Most played first.
			} else if (mode == 5) {
				before = currentRank < previousRank; // Least played first.
			} else {
				before = currentRank < previousRank;
			}

			if (currentRank == previousRank) {
				int nameOrder = compareNames(current.path, files[j].path);
				before = mode == 4 ? nameOrder > 0 : nameOrder < 0;
			} else if (mode == 4) {
				before = false;
			}

			if (!before) break;
			files[j + 1] = files[j];
			ranks[j + 1] = ranks[j];
			j--;
		}
		files[j + 1] = current;
		ranks[j + 1] = currentRank;
	}
}

void screen_rom::rebuildVisibleFiles() {
	numVisibleFiles = 0;
	unsigned char filter = emulator.settings.libraryFilter;
	for (int i = 0; i < numFiles && numVisibleFiles < 64; i++) {
		const char* filename = files[i].path;
		bool include = filter == 0 ||
			(filter == 1 && findFavorite(filename) >= 0) ||
			(filter == 2 && findRecent(filename) >= 0) ||
			(filter == 3 && findPlaytime(filename) == 0) ||
			(filter == 4 && hasFileExtension(filename, ".gbc")) ||
			(filter == 5 && hasFileExtension(filename, ".gbz"));
		if (include && activeCollection >= 0) {
			include = (libraryDataCollectionMask(filename) & (unsigned char)(1U << activeCollection)) != 0;
		}
		if (include && searchQuery[0]) include = matchesSearch(filename);
		if (include) visibleIndices[numVisibleFiles++] = i;
	}
	if (selectedFile >= numVisibleFiles) selectedFile = numVisibleFiles > 0 ? numVisibleFiles - 1 : 0;
	if (!numVisibleFiles) detailsMode = false;
}

void screen_rom::discoverFiles() {
	files = new foundFile[64];
	numFiles = 0;
	FindFiles("\\\\fls0\\*.gbz", files, numFiles);			// compressed gameboy ROM with utility
	FindFiles("\\\\fls0\\*.gbc", files, numFiles);			// gameboy color
	FindFiles("\\\\fls0\\*.gb", files, numFiles);			// gameboy
	sortFiles();
	rebuildVisibleFiles();
	// TODO : These don't work on Prizm?
	// FindFiles("\\\\fls0\\Games\\*.gb", files, numFiles);
	// FindFiles("\\\\fls0\\ROMS\\*.gb", files, numFiles);
}


void screen_rom::drawGameDetails() {
	ResolveBG(bg_menu);
	EnableStatusArea(3);

	const char* filename = files[visibleIndices[selectedFile]].path;
	unsigned char header[0x150];
	int fileSize = -1;
	bool valid = readGameHeader(filename, header, fileSize);

	const char* format = "GAME BOY";
	int length = strlen(filename);
	if (length >= 4 && (filename[length - 3] == 'g' || filename[length - 3] == 'G') &&
		(filename[length - 2] == 'b' || filename[length - 2] == 'B') &&
		(filename[length - 1] == 'c' || filename[length - 1] == 'C')) {
		format = "GAME BOY COLOR";
	} else if (length >= 4 && (filename[length - 3] == 'g' || filename[length - 3] == 'G') &&
		(filename[length - 2] == 'b' || filename[length - 2] == 'B') &&
		(filename[length - 1] == 'z' || filename[length - 1] == 'Z')) {
		format = "COMPRESSED";
	}

	char title[24];
	strcpy(title, "HEADER UNAVAILABLE");
	bool checksumValid = false;
	if (valid) {
		int titleLength = 0;
		for (int i = 0; i < 16; i++) {
			unsigned char ch = header[ROM_OFFSET_NAME + i];
			if (ch == 0 || ch == 0x80 || ch == 0xC0) break;
			if (ch < 32 || ch > 126) ch = '?';
			title[titleLength++] = (char)ch;
		}
		title[titleLength] = 0;
		if (!titleLength) strcpy(title, "UNTITLED");

		unsigned char checksum = 0;
		for (int i = 0x134; i <= 0x14C; i++) checksum = (unsigned char)(checksum - header[i] - 1);
		checksumValid = checksum == header[0x14D];
	}

	unsigned int playedSeconds = findPlaytime(filename);
	unsigned int playedMinutes = playedSeconds / 60;
	char playtimeText[24];
	if (playedMinutes >= 60) {
		sprintf(playtimeText, "%uH %uM", playedMinutes / 60, playedMinutes % 60);
	} else if (playedMinutes > 0) {
		sprintf(playtimeText, "%u MIN", playedMinutes);
	} else {
		strcpy(playtimeText, playedSeconds ? "UNDER 1 MIN" : "NOT PLAYED");
	}

	char fileSizeText[24];
	if (fileSize >= 0) sprintf(fileSizeText, "%d KB", fileSize / 1024);
	else strcpy(fileSizeText, "UNAVAILABLE");

	// Application header and accent rule.
	display_fill headerBar;
	headerBar.x1 = 0; headerBar.x2 = 383; headerBar.y1 = 0; headerBar.y2 = 43; headerBar.mode = 1;
	Bdisp_AreaClr(&headerBar, 1, getUIHeaderColor());
	display_fill accent;
	accent.x1 = 0; accent.x2 = 383; accent.y1 = 42; accent.y2 = 45; accent.mode = 1;
	Bdisp_AreaClr(&accent, 1, getUIAccentColor());
	Print(12, 5, "PRIZMGBC", true, getUITextColor());
	Print(12, 24, "GAME INFORMATION", false, getUIAccentColor());
	Print(300, 5, "v1.5.0 DEV", false, getUIAccentColor());

	// Game identity card.
	display_fill identity;
	identity.x1 = 8; identity.x2 = 375; identity.y1 = 52; identity.y2 = 99; identity.mode = 1;
	Bdisp_AreaClr(&identity, 1, getUIPanelColor());
	Print(18, 58, valid ? "INTERNAL GAME TITLE" : "GAME FILE", false, getUIAccentColor());
	printFitted(18, 74, title, 242, true, getUITextColor());
	printFitted(18, 88, filename, 242, false, getUISecondaryTextColor());
	printFitted(275, 60, format, 91, true, getUIAccentColor());
	Print(275, 79, fileSizeText, false, getUITextColor());


	// Technical cartridge information.
	display_fill technical;
	technical.x1 = 8; technical.x2 = 187; technical.y1 = 106; technical.y2 = 183; technical.mode = 1;
	Bdisp_AreaClr(&technical, 1, getUIHeaderColor());
	Print(17, 111, "CARTRIDGE", false, getUIAccentColor());
	if (valid) {
		Print(17, 128, "MAPPER", false, getUISecondaryTextColor());
		printFitted(17, 141, cartridgeTypeName(header[ROM_OFFSET_TYPE]), 160, true, getUITextColor());
		Print(17, 158, "ROM / RAM  /  HEADER", false, getUISecondaryTextColor());
		char memoryText[48];
		sprintf(memoryText, "%s / %s  %s", romSizeName(header[ROM_OFFSET_ROM_SIZE]),
			ramSizeName(header[ROM_OFFSET_RAM_SIZE]), checksumValid ? "CHK OK" : "CHK BAD");
		printFitted(17, 171, memoryText, 160, false, getUITextColor());
	} else {
		Print(17, 137, "ROM HEADER COULD", false, getUITextColor());
		Print(17, 151, "NOT BE READ", false, getUITextColor());
	}

	// Personal library information.
	display_fill library;
	library.x1 = 194; library.x2 = 375; library.y1 = 106; library.y2 = 183; library.mode = 1;
	Bdisp_AreaClr(&library, 1, getUIPanelColor());
	Print(204, 111, "YOUR LIBRARY", false, getUIAccentColor());
	Print(204, 128, "PLAYTIME", false, getUISecondaryTextColor());
	Print(204, 141, playtimeText, true, getUITextColor());
	Print(204, 158, "COLLECTIONS", false, getUISecondaryTextColor());
	char collectionText[64] = { 0 };
	unsigned char collectionMask = libraryDataCollectionMask(filename);
	int collectionCount = libraryDataCollectionCount();
	for (int i = 0; i < collectionCount && i < LIBRARY_DATA_MAX_COLLECTIONS; i++) {
		if (!(collectionMask & (unsigned char)(1U << i))) continue;
		const char* name = libraryDataCollectionName(i);
		if (!name || !name[0]) continue;
		int used = strlen(collectionText);
		int available = (int)sizeof(collectionText) - used - 1;
		if (used > 0 && available > 2) {
			strcat(collectionText, ", ");
			available -= 2;
		}
		if (available <= 0) break;
		strncat(collectionText, name, available);
	}
	if (!collectionText[0]) strcpy(collectionText, "NO COLLECTION");
	printFitted(204, 171, collectionText, 160, false, getUITextColor());
	if (findFavorite(filename) >= 0) Print(330, 111, "FAV *", true, getUIWarningColor());

	// Function-key actions stay aligned with the physical keyboard.
	display_fill footer;
	footer.x1 = 0; footer.x2 = 383; footer.y1 = 192; footer.y2 = 215; footer.mode = 1;
	Bdisp_AreaClr(&footer, 1, getUIHeaderColor());
	Print(10, 198, "EXE BACK", false, getUISecondaryTextColor());
	Print(143, 198, findFavorite(filename) >= 0 ? "F3 UNFAVOURITE" : "F3 FAVOURITE", false, getUIWarningColor());
	Print(300, 198, "F6 PLAY", false, getUIAccentColor());
	DrawFrame(0);
}
void screen_rom::drawFiles() {
	if (detailsMode) { drawGameDetails(); return; }
	ResolveBG(bg_menu);
	EnableStatusArea(3);

	// Clean, high-contrast application header.
	display_fill header;
	header.x1 = 0; header.x2 = 383; header.y1 = 0; header.y2 = 43; header.mode = 1;
	Bdisp_AreaClr(&header, 1, getUIHeaderColor());
	display_fill accent;
	accent.x1 = 0; accent.x2 = 383; accent.y1 = 42; accent.y2 = 45; accent.mode = 1;
	Bdisp_AreaClr(&accent, 1, getUIAccentColor());
	Print(12, 5, "PRIZMGBC", true, getUITextColor());
	Print(12, 24, searchQuery[0] ? "GAME LIBRARY / SEARCH" : "GAME LIBRARY", false, getUIAccentColor());
	Print(140, 5, "ALPHA SEARCH", false, getUISecondaryTextColor());
	if (activeCollection >= 0 && activeCollection < libraryDataCollectionCount()) {
		char collectionLabel[32] = "COLL: ";
		strncat(collectionLabel, libraryDataCollectionName(activeCollection), sizeof(collectionLabel) - strlen(collectionLabel) - 1);
		printFitted(140, 24, collectionLabel, 145, false, getUIAccentColor());
	} else {
		Print(140, 24, "OPTN COLLECTIONS", false, getUISecondaryTextColor());
	}
	char countText[24];
	sprintf(countText, "%d GAMES", numVisibleFiles);
	Print(286, 5, "v1.5.0 DEV", false, getUIAccentColor());
	Print(300, 24, countText, false, getUISecondaryTextColor());

	// Main library and game information panels.
	display_fill list;
	list.x1 = 7; list.x2 = 254; list.y1 = 52; list.y2 = 181; list.mode = 1;
	Bdisp_AreaClr(&list, 1, getUIPanelColor());
	display_fill detail;
	detail.x1 = 261; detail.x2 = 376; detail.y1 = 52; detail.y2 = 181; detail.mode = 1;
	Bdisp_AreaClr(&detail, 1, getUIHeaderColor());

	if (!numVisibleFiles) {
		Print(20, 82, numFiles ? "NO MATCHING GAMES" : "LIBRARY EMPTY", true, getUITextColor());
		Print(20, 103, numFiles ? "Change filter or clear search." : "Add game files to the", false, getUISecondaryTextColor());
		Print(20, 117, numFiles ? "Use ALPHA to edit search." : "calculator root folder.", false, getUISecondaryTextColor());
		Print(20, 145, "GB  /  GBC  /  GBZ", false, getUIAccentColor());
	} else {
		const char* sortNames[] = { "NAME A-Z", "RECENT", "FAVOURITES", "MOST PLAYED", "NAME Z-A", "LEAST PLAYED", "UNPLAYED" };
		const char* filterNames[] = { "ALL", "FAVOURITES", "RECENT", "UNPLAYED", "GAME BOY COLOR", "COMPRESSED" };
		printFitted(16, 56, sortNames[emulator.settings.sortMode < 7 ? emulator.settings.sortMode : 0], 112, false, getUIAccentColor());
		printFitted(145, 56, searchQuery[0] ? searchQuery : filterNames[emulator.settings.libraryFilter < 6 ? emulator.settings.libraryFilter : 0], 104, false, getUISecondaryTextColor());
		if (!gridMode) {
			int firstVisible = curScroll > 1 ? (curScroll + 14) / 16 : 0;
			int lastVisible = (curScroll + 102) / 16 + 1;
			if (lastVisible > numVisibleFiles) lastVisible = numVisibleFiles;
			for (int i = firstVisible; i < lastVisible && i < numVisibleFiles; i++) {
				int fileIndex = visibleIndices[i];
				int curY = i * 16 - curScroll + 73;
				if (curY >= 72 && curY < 176) {
					bool isRecent = findRecent(files[fileIndex].path) >= 0;
					bool isFavorite = findFavorite(files[fileIndex].path) >= 0;
					if (i == selectedFile) {
						display_fill selected;
						selected.x1 = 10; selected.x2 = 251;
						selected.y1 = curY - 2; selected.y2 = curY + 12;
						selected.mode = 1;
						Bdisp_AreaClr(&selected, 1, getUISelectionColor());
						display_fill marker;
						marker.x1 = 10; marker.x2 = 13;
						marker.y1 = curY - 2; marker.y2 = curY + 12;
						marker.mode = 1;
						Bdisp_AreaClr(&marker, 1, getUIAccentColor());
					}
					char index[8];
					sprintf(index, "%02d", i + 1);
					Print(18, curY, index, false, getUISecondaryTextColor());
					printFitted(43, curY, files[fileIndex].path, 164, i == selectedFile, getUITextColor());
					if (isRecent) Print(216, curY, "R", false, getUIAccentColor());
					if (isFavorite) Print(232, curY, "*", true, getUIWarningColor());
				}
			}
		} else {
			for (int slot = 0; slot < 6; slot++) {
				int visibleIndex = curScroll + slot;
				if (visibleIndex >= numVisibleFiles) break;
				int fileIndex = visibleIndices[visibleIndex];
				int column = slot % 2;
				int row = slot / 2;
				int x = 12 + column * 120;
				int y = 78 + row * 35;
				display_fill tile;
				tile.x1 = x; tile.x2 = x + 113;
				tile.y1 = y; tile.y2 = y + 29; tile.mode = 1;
				Bdisp_AreaClr(&tile, 1, visibleIndex == selectedFile ? getUISelectionColor() : getUICardColor());
				if (visibleIndex == selectedFile) {
					display_fill marker;
					marker.x1 = x; marker.x2 = x + 3;
					marker.y1 = y; marker.y2 = y + 29; marker.mode = 1;
					Bdisp_AreaClr(&marker, 1, getUIAccentColor());
				}
				printFitted(x + 8, y + 6, files[fileIndex].path, 96,
					visibleIndex == selectedFile, getUITextColor());
				Print(x + 8, y + 19, findFavorite(files[fileIndex].path) >= 0 ? "FAVOURITE" :
					(findRecent(files[fileIndex].path) >= 0 ? "RECENT" : "GAME FILE"),
					false, getUISecondaryTextColor());
			}
		}

		// Selected game information. Keep every value inside the narrow right panel.
		const char* filename = files[visibleIndices[selectedFile]].path;
		Print(270, 59, "SELECTED GAME", false, getUIAccentColor());
		printFitted(270, 76, filename, 96, true, getUITextColor());

		display_fill separator1;
		separator1.x1 = 270; separator1.x2 = 367; separator1.y1 = 96; separator1.y2 = 96; separator1.mode = 1;
		Bdisp_AreaClr(&separator1, 1, getUIBorderColor());

		const char* format = "GAME BOY";
		if (hasFileExtension(filename, ".gbc")) format = "GAME BOY COLOR";
		else if (hasFileExtension(filename, ".gbz")) format = "COMPRESSED GB";
		Print(270, 103, "FORMAT", false, getUISecondaryTextColor());
		printFitted(270, 118, format, 96, true, getUITextColor());

		display_fill separator2;
		separator2.x1 = 270; separator2.x2 = 367; separator2.y1 = 137; separator2.y2 = 137; separator2.mode = 1;
		Bdisp_AreaClr(&separator2, 1, getUIBorderColor());

		unsigned int playedSeconds = findPlaytime(filename);
		char playedText[20];
		if (playedSeconds >= 3600) sprintf(playedText, "%uH %uM", playedSeconds / 3600, (playedSeconds / 60) % 60);
		else if (playedSeconds >= 60) sprintf(playedText, "%u MIN", playedSeconds / 60);
		else strcpy(playedText, playedSeconds ? "UNDER 1 MIN" : "NOT PLAYED");
		Print(270, 144, "PLAYTIME", false, getUISecondaryTextColor());
		printFitted(270, 159, playedText, 96, true, getUITextColor());

		const char* status = findFavorite(filename) >= 0 ? "FAVOURITE" :
			(findRecent(filename) >= 0 ? "RECENT" : "NOT PLAYED");
		printFitted(270, 174, status, 96, false,
			findFavorite(filename) >= 0 ? getUIWarningColor() : getUISecondaryTextColor());
	}

	// Consistent footer navigation.
	display_fill footer;
	footer.x1 = 0; footer.x2 = 383; footer.y1 = 184; footer.y2 = 215; footer.mode = 1;
	Bdisp_AreaClr(&footer, 1, getUIHeaderColor());

	// Place each action directly above its physical function-key position.
	const int actionCenters[] = { 32, 96, 160, 224, 288, 352 };
	const char* actionLabels[] = { "LAST ROM", "SETTINGS", "FAV", gridMode ? "LIST" : "GRID", "NOTES", "PLAY" };
	const char* keyLabels[] = { "F1", "F2", "F3", "F4", "F5", "F6" };
	const unsigned short actionColors[] = { emulator.settings.recentCount ? getUIAccentColor() : getUISecondaryTextColor(), getUISecondaryTextColor(), getUIWarningColor(), getUIAccentColor(), getUIAccentColor(), getUIAccentColor() };
	for (int i = 0; i < 6; i++) {
		Print(actionCenters[i] - PrintWidth(actionLabels[i]) / 2, 187,
			actionLabels[i], false, actionColors[i]);
		Print(actionCenters[i] - PrintWidth(keyLabels[i]) / 2, 201,
			keyLabels[i], true, getUITextColor());
	}
	DrawFrame(0);
}
bool screen_rom::matchesSearch(const char* filename) const {
	if (!searchQuery[0]) return true;
	if (containsInsensitive(filename, searchQuery)) return true;

	unsigned char header[0x150];
	int fileSize = -1;
	if (!readGameHeader(filename, header, fileSize)) return false;

	char title[17];
	int length = 0;
	for (int i = 0; i < 16; i++) {
		unsigned char ch = header[ROM_OFFSET_NAME + i];
		if (ch == 0 || ch == 0x80 || ch == 0xC0) break;
		if (ch < 32 || ch > 126) ch = '?';
		title[length++] = (char)ch;
	}
	title[length] = 0;
	return containsInsensitive(title, searchQuery);
}

bool screen_rom::editText(char* value, int capacity, const char* heading) {
	if (!value || capacity < 2) return false;
	int start = 0;
	int cursor = strlen(value);
	int key = 0;
	while (1) {
		ResolveBG(bg_menu);
		EnableStatusArea(3);
		display_fill panel;
		panel.x1 = 8; panel.x2 = 375; panel.y1 = 48; panel.y2 = 169; panel.mode = 1;
		Bdisp_AreaClr(&panel, 1, getUIPanelColor());
		Print(18, 14, "PRIZMGBC", true, getUITextColor());
		Print(18, 31, heading, false, getUIAccentColor());
		Print(18, 66, "NAME", false, getUISecondaryTextColor());
		display_fill field;
		field.x1 = 16; field.x2 = 367; field.y1 = 88; field.y2 = 121; field.mode = 1;
		Bdisp_AreaClr(&field, 1, getUICardColor());
		DisplayMBString((unsigned char*)value, start, cursor, 24, 98);
		Print(18, 139, "EXE  SAVE", false, getUIAccentColor());
		Print(180, 139, "EXIT  CANCEL", false, getUISecondaryTextColor());
		Print(18, 154, "AC  CLEAR TEXT", false, getUISecondaryTextColor());
		DrawFrame(0);

		int result = GetKey(&key);
		if (result != 1) continue;
		if (key == KEY_CTRL_EXE) return true;
		if (key == KEY_CTRL_EXIT || key == KEY_CTRL_MENU) return false;
		if (key == KEY_CTRL_AC) {
			value[0] = 0;
			start = 0;
			cursor = 0;
		} else if (key < 30000) {
			cursor = EditMBStringChar((unsigned char*)value, capacity - 1, cursor, key);
		} else {
			EditMBStringCtrl((unsigned char*)value, capacity - 1, &start, &cursor, &key, 24, 98);
		}
	}
}

void screen_rom::handleSearch() {
	char edited[32];
	strncpy(edited, searchQuery, sizeof(edited) - 1);
	edited[sizeof(edited) - 1] = 0;
	if (!editText(edited, sizeof(edited), "SEARCH FILENAME OR GAME TITLE")) {
		drawFiles();
		return;
	}

	char selectedName[32] = { 0 };
	if (numVisibleFiles && selectedFile >= 0 && selectedFile < numVisibleFiles) {
		strcpy(selectedName, files[visibleIndices[selectedFile]].path);
	}
	strncpy(searchQuery, edited, sizeof(searchQuery) - 1);
	searchQuery[sizeof(searchQuery) - 1] = 0;
	selectedFile = 0;
	rebuildVisibleFiles();
	int retained = findFileIndex(selectedName);
	if (retained >= 0) selectedFile = retained;
	curScroll = 0;
	if (numVisibleFiles) checkScroll();
	drawFiles();
}

void screen_rom::handleCollections() {
	int count = libraryDataCollectionCount();
	int selectedCollection = activeCollection >= 0 && activeCollection < count ? activeCollection : 0;
	int collectionScroll = 0;
	char selectedRom[32] = { 0 };
	if (numVisibleFiles && selectedFile >= 0 && selectedFile < numVisibleFiles) {
		strcpy(selectedRom, files[visibleIndices[selectedFile]].path);
	}
	char status[32] = { 0 };
	bool closeManager = false;

	while (!closeManager) {
		count = libraryDataCollectionCount();
		if (selectedCollection >= count) selectedCollection = count > 0 ? count - 1 : 0;
		if (selectedCollection < collectionScroll) collectionScroll = selectedCollection;
		if (selectedCollection >= collectionScroll + 6) collectionScroll = selectedCollection - 5;
		ResolveBG(bg_menu);
		EnableStatusArea(3);
		display_fill header;
		header.x1 = 0; header.x2 = 383; header.y1 = 0; header.y2 = 43; header.mode = 1;
		Bdisp_AreaClr(&header, 1, getUIHeaderColor());
		Print(12, 5, "PRIZMGBC", true, getUITextColor());
		Print(12, 24, "GAME COLLECTIONS", false, getUIAccentColor());
		char countLabel[16];
		sprintf(countLabel, "%d / %d", count, LIBRARY_DATA_MAX_COLLECTIONS);
		Print(300, 24, countLabel, false, getUISecondaryTextColor());

		display_fill list;
		list.x1 = 8; list.x2 = 244; list.y1 = 52; list.y2 = 176; list.mode = 1;
		Bdisp_AreaClr(&list, 1, getUIPanelColor());
		display_fill detail;
		detail.x1 = 252; detail.x2 = 375; detail.y1 = 52; detail.y2 = 176; detail.mode = 1;
		Bdisp_AreaClr(&detail, 1, getUIHeaderColor());
		Print(18, 57, "COLLECTION / GAMES", false, getUIAccentColor());
		if (!count) {
			Print(18, 89, "NO COLLECTIONS YET", true, getUITextColor());
			Print(18, 109, "Press F1 to create one.", false, getUISecondaryTextColor());
		} else {
			for (int row = 0; row < 6 && collectionScroll + row < count; row++) {
				int i = collectionScroll + row;
				int y = 78 + row * 16;
				if (i == selectedCollection) {
					display_fill selected;
					selected.x1 = 13; selected.x2 = 238; selected.y1 = y - 3; selected.y2 = y + 13; selected.mode = 1;
					Bdisp_AreaClr(&selected, 1, getUISelectionColor());
				}
				printFitted(20, y, libraryDataCollectionName(i), 184, i == selectedCollection, getUITextColor());
				char memberCountText[8];
				sprintf(memberCountText, "%d", libraryDataCollectionMemberCount(i));
				Print(225 - PrintWidth(memberCountText), y, memberCountText, false, getUISecondaryTextColor());
			}
		}

		Print(260, 59, "SELECTED GAME", false, getUIAccentColor());
		bool hasGame = numVisibleFiles > 0 && selectedFile >= 0 && selectedFile < numVisibleFiles;
		if (hasGame) {
			const char* filename = files[visibleIndices[selectedFile]].path;
			printFitted(260, 78, filename, 105, true, getUITextColor());
			Print(260, 105, "MEMBERSHIP", false, getUISecondaryTextColor());
			bool assigned = count > 0 && (libraryDataCollectionMask(filename) & (unsigned char)(1U << selectedCollection));
			Print(260, 121, assigned ? "ASSIGNED" : "NOT ASSIGNED", true,
				assigned ? getUIAccentColor() : getUISecondaryTextColor());
		} else {
			Print(260, 82, "NO GAME SELECTED", false, getUISecondaryTextColor());
		}
		printFitted(260, 155, status, 108, false, getUIWarningColor());

		display_fill footer;
		footer.x1 = 0; footer.x2 = 383; footer.y1 = 184; footer.y2 = 215; footer.mode = 1;
		Bdisp_AreaClr(&footer, 1, getUIHeaderColor());
		const int centers[] = { 32, 96, 160, 224, 288, 352 };
		const char* labels[] = { "NEW", "RENAME", "ASSIGN", "DELETE", "CLEAR COLL.", "VIEW" };
		const char* keys[] = { "F1", "F2", "F3", "F4", "F5", "F6" };
		for (int i = 0; i < 6; i++) {
			Print(centers[i] - PrintWidth(labels[i]) / 2, 187, labels[i], false, getUIAccentColor());
			Print(centers[i] - PrintWidth(keys[i]) / 2, 201, keys[i], true, getUITextColor());
		}
		DrawFrame(0);

		int key = 0;
		int result = GetKey(&key);
		if (result != 1) continue;
		if (key == KEY_CTRL_EXIT || key == KEY_CTRL_MENU) {
			closeManager = true;
		} else if (key == KEY_CTRL_UP) {
			if (count) selectedCollection = (selectedCollection + count - 1) % count;
		} else if (key == KEY_CTRL_DOWN) {
			if (count) selectedCollection = (selectedCollection + 1) % count;
		} else if (key == KEY_CTRL_F1) {
			char name[LIBRARY_DATA_COLLECTION_NAME] = { 0 };
			if (editText(name, sizeof(name), "CREATE COLLECTION")) {
				if (libraryDataCreateCollection(name)) status[0] = 0;
				else strcpy(status, "CREATE FAILED / LIMIT OR NAME");
			}
		} else if (key == KEY_CTRL_F2) {
			if (count) {
				char name[LIBRARY_DATA_COLLECTION_NAME] = { 0 };
				strncpy(name, libraryDataCollectionName(selectedCollection), sizeof(name) - 1);
				if (editText(name, sizeof(name), "RENAME COLLECTION")) {
					if (libraryDataRenameCollection(selectedCollection, name)) status[0] = 0;
					else strcpy(status, "RENAME FAILED / CHECK NAME");
				}
			}
		} else if (key == KEY_CTRL_F3 || key == KEY_CTRL_EXE) {
			if (count && numVisibleFiles && selectedFile >= 0 && selectedFile < numVisibleFiles) {
				const char* filename = files[visibleIndices[selectedFile]].path;
				bool assigned = (libraryDataCollectionMask(filename) & (unsigned char)(1U << selectedCollection)) != 0;
				if (libraryDataSetMembership(filename, selectedCollection, !assigned)) status[0] = 0;
				else strcpy(status, "ASSIGNMENT FAILED");
			}
		} else if (key == KEY_CTRL_F4) {
			if (count) {
				int confirm = 0;
				Print(260, 139, "DELETE COLLECTION?", false, getUIWarningColor());
				Print(260, 155, "EXE YES / EXIT NO", false, getUISecondaryTextColor());
				DrawFrame(0);
				if (GetKey(&confirm) == 1 && confirm == KEY_CTRL_EXE) {
					if (libraryDataDeleteCollection(selectedCollection)) {
						if (activeCollection == selectedCollection) activeCollection = -1;
						else if (activeCollection > selectedCollection) activeCollection--;
						status[0] = 0;
					} else strcpy(status, "DELETE FAILED");
				}
			}
		} else if (key == KEY_CTRL_F5) {
			activeCollection = -1;
			closeManager = true;
		} else if (key == KEY_CTRL_F6) {
			if (count) {
				activeCollection = selectedCollection;
				closeManager = true;
			}
		}
	}
	selectedFile = 0;
	rebuildVisibleFiles();
	int retained = findFileIndex(selectedRom);
	if (retained >= 0) selectedFile = retained;
	curScroll = 0;
	if (numVisibleFiles) checkScroll();
	drawFiles();
}

void screen_rom::setup() {
	files = NULL;
	numFiles = 0;
	numVisibleFiles = 0;
	selectedFile = 0;
	loadedFile = -1;
	curScroll = 0;
	gridMode = emulator.settings.libraryView == 1;
	detailsMode = false;
	hadLoadedRom = false;
	activeCollection = -1;
	searchQuery[0] = 0;
}

void screen_rom::select() {
	// Keep the library viewport deterministic every time the screen is opened.
	curScroll = 0;
	detailsMode = false;

	// file discovery doesn't work well when rom file is currently active, so we close it
	loadedFile = -1;
	bool wasLoaded = mbc.romFile != 0;
	hadLoadedRom = wasLoaded;
	if (wasLoaded) {
		Bfile_CloseFile_OS(mbc.romFile);
		mbc.romFile = 0;
	}

	// Keep the ROM directory snapshot in memory while navigating between the
	// library and gameplay. Re-scanning three file patterns on every MENU exit
	// made returning to the library unnecessarily slow.
	if (!files) {
		discoverFiles();
	} else {
		// Recent order is updated when a game launches. Alphabetical and
		// favourite order do not change during gameplay, so only re-sort on
		// return when playtime-based ranking may have changed.
		if (emulator.settings.sortMode == 3 || emulator.settings.sortMode == 5) {
			sortFiles();
		}
		rebuildVisibleFiles();
	}

	// drawFiles() clears and paints the complete library screen itself.
	// Avoid clearing the canvas and drawing a preview immediately before it.

	// if our selected file from settings is in the rom list
	selectedFile = 0;
	for (int i = 0; i < numVisibleFiles; i++) {
		if (!strcmp(files[visibleIndices[i]].path, emulator.settings.selectedRom)) {
			selectedFile = i;
			if (wasLoaded) {
				loadedFile = i;
			}
			break;
		}
	}
	
	if (numVisibleFiles) checkScroll();
	drawFiles();
}

void screen_rom::deselect() {
	if (numVisibleFiles) {
		strcpy(emulator.settings.selectedRom, files[visibleIndices[selectedFile]].path);
		if (selectedFile == loadedFile) {
			char romFile[64];
			unsigned short pFile[256];
			strcpy(romFile, "\\\\fls0\\");
			strcat(romFile, files[visibleIndices[selectedFile]].path);
			Bfile_StrToName_ncpy(pFile, (const char*) romFile, strlen(romFile) + 2);
			mbc.romFile = Bfile_OpenFile_OS(pFile, READ, 0);
		}
	}

	// Keep the discovered file list allocated for the next screen visit.
	// It is refreshed on first entry and reused across game launches.

	emulator.saveSettings();

	emulator.pausePreviewValid = false;
}

bool screen_rom::checkScroll() {
	if (gridMode) {
		int page = (selectedFile / 6) * 6;
		bool changed = curScroll != page;
		curScroll = page;
		return changed;
	}
	int selectY = selectedFile * 16 - curScroll + 73;

	if (selectY < 72) {
		curScroll = 16 * selectedFile;
		return true;
	}
	if (selectY > 180) {
		curScroll = 16 * selectedFile - 107;
		return true;
	}
	return false;
}

void screen_rom::handleUp() {
	if (numVisibleFiles) {
		selectedFile = gridMode ? (selectedFile >= 2 ? selectedFile - 2 : selectedFile) :
			(selectedFile + numVisibleFiles - 1) % numVisibleFiles;
		checkScroll();
		drawFiles();
	}
}

void screen_rom::handleDown() {
	if (numVisibleFiles) {
		if (gridMode) {
			selectedFile = selectedFile + 2 < numVisibleFiles ? selectedFile + 2 : selectedFile;
		} else {
			selectedFile = (selectedFile + 1) % numVisibleFiles;
		}
		checkScroll();
		drawFiles();
	}
}

void screen_rom::changeSort(int direction) {
	char selectedName[32] = { 0 };
	if (numVisibleFiles && selectedFile >= 0 && selectedFile < numVisibleFiles) {
		strcpy(selectedName, files[visibleIndices[selectedFile]].path);
	}
	emulator.settings.sortMode = (emulator.settings.sortMode + 7 + direction) % 7;
	sortFiles();
	selectedFile = 0;
	rebuildVisibleFiles();
	for (int i = 0; i < numVisibleFiles; i++) {
		if (!strcmp(files[visibleIndices[i]].path, selectedName)) {
			selectedFile = i;
			break;
		}
	}
	checkScroll();
	emulator.saveSettings();
	drawFiles();
}

void screen_rom::handleLeft() {
	if (gridMode) {
		if (numVisibleFiles && selectedFile % 2 == 1) selectedFile--;
		checkScroll();
		drawFiles();
	} else {
		changeSort(-1);
	}
}

void screen_rom::handleRight() {
	if (gridMode) {
		if (numVisibleFiles && selectedFile % 2 == 0 && selectedFile + 1 < numVisibleFiles) selectedFile++;
		checkScroll();
		drawFiles();
	} else {
		changeSort(1);
	}
}

void screen_rom::handleSelect() {
	if (!numVisibleFiles) return;
	detailsMode = !detailsMode;
	drawFiles();
}

int screen_rom::findFileIndex(const char* filename) const {
	if (!filename || !filename[0]) return -1;
	for (int i = 0; i < numVisibleFiles; i++) {
		if (!strcmp(files[visibleIndices[i]].path, filename)) return i;
	}
	return -1;
}

void screen_rom::handleF1() {
	int recentCount = emulator.settings.recentCount;
	if (recentCount > 5) recentCount = 5;
	if (recentCount <= 0) return;

	// Launch the most recently played ROM directly from the library.
	int recentIndex = findFileIndex(emulator.settings.recentRoms[0]);
	if (recentIndex < 0 && (emulator.settings.libraryFilter != 0 || activeCollection >= 0 || searchQuery[0])) {
		activeCollection = -1;
		searchQuery[0] = 0;
		emulator.settings.libraryFilter = 0;
		rebuildVisibleFiles();
		recentIndex = findFileIndex(emulator.settings.recentRoms[0]);
	}
	if (recentIndex < 0) return;

	selectedFile = recentIndex;
	if (hadLoadedRom) loadedFile = recentIndex;
	checkScroll();
	strcpy(emulator.settings.selectedRom, files[visibleIndices[selectedFile]].path);
	emulator.saveSettings();
	emulator.tryScreenChange(6);
}

void screen_rom::handleF4() {
	if (detailsMode) return;
	gridMode = !gridMode;
	emulator.settings.libraryView = gridMode ? 1 : 0;
	emulator.saveSettings();
	curScroll = 0;
	checkScroll();
	drawFiles();
}

void screen_rom::handleF3() {
	if (!numVisibleFiles) return;

	char filename[32];
	strcpy(filename, files[visibleIndices[selectedFile]].path);
	int favorite = findFavorite(filename);
	int count = emulator.settings.favoriteCount;
	if (count > 8) count = 8;

	if (favorite >= 0) {
		for (int i = favorite; i < count - 1; i++) {
			strcpy(emulator.settings.favoriteRoms[i], emulator.settings.favoriteRoms[i + 1]);
		}
		if (count > 0) {
			emulator.settings.favoriteRoms[count - 1][0] = 0;
			emulator.settings.favoriteCount = count - 1;
		}
	} else if (count < 8) {
		strcpy(emulator.settings.favoriteRoms[count], filename);
		emulator.settings.favoriteCount = count + 1;
	}

	emulator.saveSettings();
	rebuildVisibleFiles();
	checkScroll();
	drawFiles();
}