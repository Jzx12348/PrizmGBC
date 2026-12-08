
#include <stddef.h>
#include <stdlib.h>
#include "platform.h"
#include "emulator.h"
#include "memory.h"
#include "cgb.h"

#include "screen_rom.h"
#include "screen_settings.h"
#include "screen_play.h"
#include "screen_faq.h"
#include "screen_savestate.h"
#include "library_data.h"
#include "savestate_storage.h"

emulator_type emulator;

unsigned char getUIAccentCount() {
	return 4;
}

static unsigned short uiRGB565(unsigned char r, unsigned char g, unsigned char b) {
	return (unsigned short)(((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3));
}

unsigned char getUIThemeCount() {
	return 4;
}

const char* getUIThemeName() {
	static const char* names[] = { "GRAPHITE", "OLED", "CLASSIC", "PAPER" };
	unsigned char theme = emulator.settings.uiTheme;
	return names[theme < getUIThemeCount() ? theme : 0];
}

unsigned short getUIBackgroundColor() {
	switch (emulator.settings.uiTheme) {
		case 1: return uiRGB565(0, 0, 0);
		case 2: return uiRGB565(9, 30, 18);
		case 3: return uiRGB565(232, 232, 215);
		default: return uiRGB565(10, 12, 14);
	}
}

unsigned short getUIHeaderColor() {
	switch (emulator.settings.uiTheme) {
		case 1: return uiRGB565(0, 0, 0);
		case 2: return uiRGB565(5, 20, 11);
		case 3: return uiRGB565(245, 244, 226);
		default: return COLOR_BLACK;
	}
}

unsigned short getUIPanelColor() {
	switch (emulator.settings.uiTheme) {
		case 1: return uiRGB565(12, 14, 18);
		case 2: return uiRGB565(18, 50, 30);
		case 3: return uiRGB565(213, 220, 203);
		default: return COLOR_DARKGRAY;
	}
}

unsigned short getUICardColor() {
	switch (emulator.settings.uiTheme) {
		case 1: return uiRGB565(0, 0, 0);
		case 2: return uiRGB565(11, 38, 22);
		case 3: return uiRGB565(245, 244, 226);
		default: return uiRGB565(14, 17, 19);
	}
}

unsigned short getUIBorderColor() {
	switch (emulator.settings.uiTheme) {
		case 1: return uiRGB565(38, 42, 50);
		case 2: return uiRGB565(48, 92, 58);
		case 3: return uiRGB565(171, 184, 163);
		default: return uiRGB565(48, 58, 56);
	}
}

unsigned short getUITextColor() {
	switch (emulator.settings.uiTheme) {
		case 2: return uiRGB565(225, 244, 220);
		case 3: return uiRGB565(38, 49, 41);
		default: return uiRGB565(238, 244, 250);
	}
}

unsigned short getUISecondaryTextColor() {
	switch (emulator.settings.uiTheme) {
		case 1: return uiRGB565(145, 156, 170);
		case 2: return uiRGB565(153, 188, 156);
		case 3: return uiRGB565(83, 98, 82);
		default: return COLOR_SILVER;
	}
}

unsigned short getUIWarningColor() {
	switch (emulator.settings.uiTheme) {
		case 1: return uiRGB565(255, 195, 70);
		case 2: return uiRGB565(220, 194, 88);
		case 3: return uiRGB565(151, 88, 28);
		default: return COLOR_YELLOW;
	}
}

unsigned short getUIAccentColor() {
	if (emulator.settings.uiTheme == 3) {
		switch (emulator.settings.uiAccent) {
			case 1: return uiRGB565(0, 105, 130);
			case 2: return uiRGB565(135, 91, 0);
			case 3: return uiRGB565(151, 65, 24);
			default: return uiRGB565(36, 111, 62);
		}
	}
	switch (emulator.settings.uiAccent) {
		case 1: return COLOR_LIGHTCYAN;
		case 2: return COLOR_YELLOW;
		case 3: return COLOR_ORANGE;
		default: return COLOR_LIGHTGREEN;
	}
}

unsigned short getUISelectionColor() {
	if (emulator.settings.uiTheme == 3) {
		switch (emulator.settings.uiAccent) {
			case 1: return uiRGB565(185, 222, 230);
			case 2: return uiRGB565(236, 220, 166);
			case 3: return uiRGB565(235, 204, 184);
			default: return uiRGB565(190, 220, 194);
		}
	}
	switch (emulator.settings.uiAccent) {
		case 1: return COLOR_DARKCYAN;
		case 2: return COLOR_BROWN;
		case 3: return COLOR_DARKRED;
		default: return COLOR_DARKGREEN;
	}
}

const char* getUIAccentName() {
	static const char* names[] = { "MINT", "CYAN", "GOLD", "AMBER" };
	unsigned char accent = emulator.settings.uiAccent;
	return names[accent < getUIAccentCount() ? accent : 0];
}

// Main emulator functionality
void emulator_type::startUp() {
	curScreen = 0;
	// Load optional user-created library collections. Missing or invalid data
	// safely starts with an empty collection store and does not block the UI.
	libraryDataLoad();
	pausePreviewValid = false;
	pausePreviewCaptured = false;
	pausePreviewCGB = false;
	pausePreviewSlot = -1;
	pausePreviewRom[0] = 0;

	if (!loadSettings()) {
		defaultSettings();
	}
	if (settings.uiAccent >= getUIAccentCount()) settings.uiAccent = 0;
	if (settings.uiTheme >= getUIThemeCount()) settings.uiTheme = 0;
	if (settings.libraryFilter > 5) settings.libraryFilter = 0;
	if (settings.sortMode > 6) settings.sortMode = 0;

	// set up each menu screen
	memset(screens, 0, sizeof(screens));
	screens[0] = new screen_rom;
	screens[1] = new screen_settings;
	screens[2] = new screen_play;
	screens[3] = new screen_faq;
	screens[4] = new screen_savestate;

	screens[0]->fKey = 1;
	screens[1]->fKey = 2;
	screens[2]->fKey = 6;
	screens[3]->fKey = 5;
	screens[4]->fKey = 4;

	for (int i = 0; i < 6; i++) {
		if (screens[i]) {
			screens[i]->setup();
		}
	}

	curScreen = 0;
}

void emulator_type::shutDown() {
	if (curScreen >= 0 && curScreen < 6 && screens[curScreen]) {
		screens[curScreen]->deselect();
	}
}

bool emulator_type::isCGBRomLoaded() {
	screen_play* play = (screen_play*) screens[2];
	if (play && play->loadedROM[0] && !strcmp(play->loadedROM, emulator.settings.selectedRom)) {
		return cgb.isCGB;
	}

	return false;
}

void emulator_type::run() {
	screens[curScreen]->select();

	do {
		int key;
		GetKey(&key);

		switch (key) {
			case KEY_CTRL_LEFT:
				screens[curScreen]->handleLeft();
				break;
			case KEY_CTRL_RIGHT:
				screens[curScreen]->handleRight();
				break;
			case KEY_CTRL_UP:
				screens[curScreen]->handleUp();
				break;
			case KEY_CTRL_DOWN:
				screens[curScreen]->handleDown();
				break;
			case KEY_CTRL_SHIFT:
			case KEY_CTRL_EXE:
				screens[curScreen]->handleSelect();
				break;
			case KEY_CTRL_ALPHA:
				if (curScreen == 0) ((screen_rom*)screens[0])->handleSearch();
				break;
			case KEY_CTRL_OPTN:
				if (curScreen == 0) ((screen_rom*)screens[0])->handleCollections();
				break;
			case KEY_CTRL_F1:
				if (curScreen == 0 || curScreen == 4) screens[curScreen]->handleF1();
				else tryScreenChange(1);
				break;
			case KEY_CTRL_F2:
				if (curScreen == 4) screens[curScreen]->handleF2();
				else tryScreenChange(2);
				break;
			case KEY_CTRL_F3:
				screens[curScreen]->handleF3();
				break;
			case KEY_CTRL_F4:
				screens[curScreen]->handleF4();
				break;
			case KEY_CTRL_F5:
				tryScreenChange(5);
				break;
			case KEY_CTRL_F6:
				tryScreenChange(6);
				break;
		}
	} while (1);
}

void emulator_type::tryScreenChange(int targetFKey) {
	if (targetFKey == screens[curScreen]->fKey)
		return;

	for (int i = 0; i < 6; i++) {
		if (screens[i] && screens[i]->fKey == targetFKey) {
			screens[curScreen]->deselect();
			curScreen = i;
			screens[curScreen]->select();
		}
	}
}

bool emulator_type::hasGameProfile(const char* filename) {
	if (!filename || !filename[0]) return false;
	int count = settings.profileCount;
	if (count > 8) count = 8;
	for (int i = 0; i < count; i++) {
		if (!strcmp(settings.profileRoms[i], filename)) return true;
	}
	return false;
}

bool emulator_type::saveGameProfile(const char* filename) {
	if (!filename || !filename[0]) return false;
	int count = settings.profileCount;
	if (count > 8) count = 8;
	int index = -1;
	for (int i = 0; i < count; i++) {
		if (!strcmp(settings.profileRoms[i], filename)) {
			index = i;
			break;
		}
	}
	if (index < 0) {
		if (count >= 8) return false;
		index = count++;
	}
	strcpy(settings.profileRoms[index], filename);
	unsigned char* values = settings.profileValues[index];
	values[0] = settings.overclock;
	values[1] = settings.scaleMode;
	values[2] = settings.useCGBColors;
	values[3] = settings.clampSpeed;
	values[4] = (unsigned char)settings.frameSkip;
	values[5] = settings.bgColorPalette;
	values[6] = settings.obj1ColorPalette;
	values[7] = settings.obj2ColorPalette;
	values[8] = settings.sound;
	values[9] = settings.performanceDisplayMode;
	values[10] = settings.saveSlot;
	for (int i = 0; i < emu_button::MAX; i++) values[11 + i] = settings.keyMap[i];
	settings.profileCount = count;
	saveSettings();
	return true;
}

bool emulator_type::applyGameProfile(const char* filename) {
	if (!filename || !filename[0]) return false;
	int count = settings.profileCount;
	if (count > 8) count = 8;
	for (int index = 0; index < count; index++) {
		if (strcmp(settings.profileRoms[index], filename)) continue;
		const unsigned char* values = settings.profileValues[index];
		settings.overclock = values[0] ? 1 : 0;
		settings.scaleMode = values[1] < emu_scale::MAX ? values[1] : emu_scale::FIT_150;
		settings.useCGBColors = values[2] ? 1 : 0;
		settings.clampSpeed = values[3] ? 1 : 0;
		char savedFrameSkip = (char)values[4];
		settings.frameSkip = (savedFrameSkip >= -1 && savedFrameSkip <= 4) ? savedFrameSkip : -1;
		settings.bgColorPalette = values[5] < numPalettes() ? values[5] : 0;
		settings.obj1ColorPalette = values[6] < numPalettes() ? values[6] : 0;
		settings.obj2ColorPalette = values[7] < numPalettes() ? values[7] : 0;
		settings.sound = values[8] ? 1 : 0;
		settings.performanceDisplayMode = values[9] <= 2 ? values[9] : 2;
		settings.saveSlot = values[10] < 3 ? values[10] : 0;
		for (int i = 0; i < emu_button::MAX; i++) settings.keyMap[i] = values[11 + i];
		saveSettings();
		return true;
	}
	return false;
}

///////////////////////////////////////////////////////////////////////////////////////////////////
// Custom color palettes

static const char* settingsDir = "Prizoop";
static const char* settingsFile = "Settings";

void emulator_type::defaultSettings() {
	// default settings
	settings.version = SETTINGS_VERSION;
	settings.selectedRom[0] = 0;
	settings.overclock = false;
	settings.scaleMode = emu_scale::FIT_150;
	settings.frameSkip = -1;

	settings.clampSpeed = true;
	settings.useCGBColors = true;
	settings.sound = false;
	settings.performanceDisplayMode = 2;
	settings.favoriteCount = 0;
	memset(settings.favoriteRoms, 0, sizeof(settings.favoriteRoms));
	settings.recentCount = 0;
	memset(settings.recentRoms, 0, sizeof(settings.recentRoms));
	settings.sortMode = 0;
	settings.saveSlot = 0;
	settings.libraryView = 0;
	settings.uiAccent = 0;
	settings.uiTheme = 0;
	settings.libraryFilter = 0;
	settings.playtimeCount = 0;
	memset(settings.playtimeReserved, 0, sizeof(settings.playtimeReserved));
	memset(settings.playtimeRoms, 0, sizeof(settings.playtimeRoms));
	memset(settings.playtimeSeconds, 0, sizeof(settings.playtimeSeconds));
	settings.profileCount = 0;
	memset(settings.profileReserved, 0, sizeof(settings.profileReserved));
	memset(settings.profileRoms, 0, sizeof(settings.profileRoms));
	memset(settings.profileValues, 0, sizeof(settings.profileValues));

	settings.keyMap[emu_button::A] = 78;			// SHIFT
	settings.keyMap[emu_button::B] = 68;			// OPTN
	settings.keyMap[emu_button::SELECT] = 39;		// F5
	settings.keyMap[emu_button::START] = 29;		// F6
	settings.keyMap[emu_button::RIGHT] = 27;
	settings.keyMap[emu_button::LEFT] = 38;
	settings.keyMap[emu_button::UP] = 28;
	settings.keyMap[emu_button::DOWN] = 37;
	settings.keyMap[emu_button::STATE_SAVE] = 59;	// F3
	settings.keyMap[emu_button::STATE_LOAD] = 49;	// F4

	settings.faqOffset = 0;

	// simulator-only defaults
#if TARGET_WINSIM
	settings.frameSkip = 0;
#endif
}

bool emulator_type::loadSettings() {
	int len;
	if (!MCSGetDlen2((unsigned char*) settingsDir, (unsigned char*) settingsFile, &len)) {
		emulator_settings readSettings;
		memset(&readSettings, 0, sizeof(readSettings));
		const int v8Size = (int)offsetof(emulator_settings, recentCount);
		const int v11Size = (int)offsetof(emulator_settings, playtimeCount);
		const int v12Size = (int)offsetof(emulator_settings, profileCount);
		const int v9Size = v11Size - 4;
		if ((len == sizeof(readSettings) || len == v12Size || len == v11Size || len == v9Size || len == v8Size) &&
			!MCSGetData1(0, len, &readSettings)) {
			if (readSettings.version == 15 && len == sizeof(readSettings)) {
				memcpy(&emulator.settings, &readSettings, sizeof(emulator_settings));
				emulator.settings.uiTheme = 0; // New theme field occupied a previously reserved byte.
				if (emulator.settings.performanceDisplayMode > 2)
					emulator.settings.performanceDisplayMode = 2;
				emulator.settings.version = SETTINGS_VERSION;
				return true;
			}

			if (readSettings.version == SETTINGS_VERSION && len == sizeof(readSettings)) {
				memcpy(&emulator.settings, &readSettings, sizeof(emulator_settings));
				if (emulator.settings.performanceDisplayMode > 2)
					emulator.settings.performanceDisplayMode = 2;
				if (emulator.settings.uiTheme >= getUIThemeCount())
					emulator.settings.uiTheme = 0;
				return true;
			}

			// v1.4.0 settings: upgrade the former FPS on/off toggle to display modes.
			// Existing ON users retain the full FPS + frame-skip overlay; OFF stays OFF.
			if (readSettings.version == 14 && len == sizeof(readSettings)) {
				memcpy(&emulator.settings, &readSettings, sizeof(emulator_settings));
				emulator.settings.uiTheme = 0;
				emulator.settings.performanceDisplayMode = readSettings.performanceDisplayMode ? 2 : 0;
				int profileCount = emulator.settings.profileCount;
				if (profileCount > 8) profileCount = 8;
				for (int i = 0; i < profileCount; i++)
					emulator.settings.profileValues[i][9] = emulator.settings.profileValues[i][9] ? 2 : 0;
				emulator.settings.version = SETTINGS_VERSION;
				return true;
			}

			// v1.3.0 development builds using the previous default S/L save-state keys.
			if (readSettings.version == 13 && len == sizeof(readSettings)) {
				memcpy(&emulator.settings, &readSettings, sizeof(emulator_settings));
				emulator.settings.uiTheme = 0;
				emulator.settings.performanceDisplayMode = readSettings.performanceDisplayMode ? 2 : 0;
				int profileCount = emulator.settings.profileCount;
				if (profileCount > 8) profileCount = 8;
				for (int i = 0; i < profileCount; i++)
					emulator.settings.profileValues[i][9] = emulator.settings.profileValues[i][9] ? 2 : 0;
				// Update only the shipped defaults. Preserve any custom user bindings.
				if (emulator.settings.keyMap[emu_button::STATE_SAVE] == 43)
					emulator.settings.keyMap[emu_button::STATE_SAVE] = 59;
				if (emulator.settings.keyMap[emu_button::STATE_LOAD] == 25)
					emulator.settings.keyMap[emu_button::STATE_LOAD] = 49;
				emulator.settings.version = SETTINGS_VERSION;
				return true;
			}

			// v1.3.0 development builds before per-game profiles.
			if (readSettings.version == 12 && len == v12Size) {
				memcpy(&emulator.settings, &readSettings, v12Size);
				emulator.settings.uiTheme = 0;
				emulator.settings.performanceDisplayMode = readSettings.performanceDisplayMode ? 2 : 0;
				emulator.settings.profileCount = 0;
				memset(emulator.settings.profileReserved, 0, sizeof(emulator.settings.profileReserved));
				memset(emulator.settings.profileRoms, 0, sizeof(emulator.settings.profileRoms));
				memset(emulator.settings.profileValues, 0, sizeof(emulator.settings.profileValues));
				emulator.settings.version = SETTINGS_VERSION;
				return true;
			}

			// v1.3.0 development builds before playtime tracking.
			if (readSettings.version == 11 && len == v11Size) {
				memcpy(&emulator.settings, &readSettings, v11Size);
				emulator.settings.uiTheme = 0;
				emulator.settings.performanceDisplayMode = readSettings.performanceDisplayMode ? 2 : 0;
				emulator.settings.playtimeCount = 0;
				memset(emulator.settings.playtimeReserved, 0, sizeof(emulator.settings.playtimeReserved));
				memset(emulator.settings.playtimeRoms, 0, sizeof(emulator.settings.playtimeRoms));
				memset(emulator.settings.playtimeSeconds, 0, sizeof(emulator.settings.playtimeSeconds));
				emulator.settings.version = SETTINGS_VERSION;
				return true;
			}

			// Preserve v1.2.0 settings while introducing the persistent library view.
			if (readSettings.version == 10 && len == v11Size) {
				memcpy(&emulator.settings, &readSettings, v11Size);
				emulator.settings.uiTheme = 0;
				emulator.settings.performanceDisplayMode = readSettings.performanceDisplayMode ? 2 : 0;
				emulator.settings.libraryView = 0;
				emulator.settings.playtimeCount = 0;
				memset(emulator.settings.playtimeReserved, 0, sizeof(emulator.settings.playtimeReserved));
				memset(emulator.settings.playtimeRoms, 0, sizeof(emulator.settings.playtimeRoms));
				memset(emulator.settings.playtimeSeconds, 0, sizeof(emulator.settings.playtimeSeconds));
				emulator.settings.version = SETTINGS_VERSION;
				return true;
			}

			// Preserve v1.2.0 development settings from before selectable save slots.
			if (readSettings.version == 9 && len == v9Size) {
				memcpy(&emulator.settings, &readSettings, v9Size);
				emulator.settings.uiTheme = 0;
				emulator.settings.performanceDisplayMode = readSettings.performanceDisplayMode ? 2 : 0;
				emulator.settings.saveSlot = 0;
				emulator.settings.libraryView = 0;
				emulator.settings.playtimeCount = 0;
				memset(emulator.settings.playtimeReserved, 0, sizeof(emulator.settings.playtimeReserved));
				memset(emulator.settings.playtimeRoms, 0, sizeof(emulator.settings.playtimeRoms));
				memset(emulator.settings.playtimeSeconds, 0, sizeof(emulator.settings.playtimeSeconds));
				emulator.settings.version = SETTINGS_VERSION;
				return true;
			}

			// Preserve v1.1.0 settings and favourites.
			if (readSettings.version == 8 && len == v8Size) {
				memcpy(&emulator.settings, &readSettings, v8Size);
				emulator.settings.uiTheme = 0;
				emulator.settings.performanceDisplayMode = readSettings.performanceDisplayMode ? 2 : 0;
				emulator.settings.recentCount = 0;
				memset(emulator.settings.recentRoms, 0, sizeof(emulator.settings.recentRoms));
				emulator.settings.sortMode = 0;
				emulator.settings.saveSlot = 0;
				emulator.settings.libraryView = 0;
				emulator.settings.playtimeCount = 0;
				memset(emulator.settings.playtimeReserved, 0, sizeof(emulator.settings.playtimeReserved));
				memset(emulator.settings.playtimeRoms, 0, sizeof(emulator.settings.playtimeRoms));
				memset(emulator.settings.playtimeSeconds, 0, sizeof(emulator.settings.playtimeSeconds));
				emulator.settings.version = SETTINGS_VERSION;
				return true;
			}
		}
	}
	return false;
}

void emulator_type::saveSettings() {
	DebugAssert(sizeof(emulator.settings) % 4 == 0);
	MCS_CreateDirectory((unsigned char*) settingsDir);
	emulator.settings.version = SETTINGS_VERSION;
	MCS_WriteItem((unsigned char*) settingsDir, (unsigned char*) settingsFile, 0, sizeof(emulator.settings), (int)(&emulator.settings));
}

///////////////////////////////////////////////////////////////////////////////////////////////////
// Custom color palettes

static colorpalette_type palettes[] = {
		{ { COLOR_LIGHTCYAN,	COLOR_CYAN,				COLOR_DARKCYAN,		COLOR_BLACK		} },
		{ { COLOR_WHITE,		COLOR_CYAN,				COLOR_MEDIUMBLUE,	COLOR_BLACK		} },
		{ { COLOR_WHITE,		COLOR_LIGHTGRAY,		COLOR_DARKGRAY,		COLOR_BLACK		} },
		{ { COLOR_WHITE,		COLOR_LIGHTGRAY,		COLOR_SLATEGRAY,	COLOR_BLACK		} },
		{ { COLOR_LIGHTGREEN, COLOR_MEDIUMSEAGREEN,	COLOR_DARKGREEN,	COLOR_BLACK			} },
		{ { COLOR_WHITE,		COLOR_MEDIUMSEAGREEN,	COLOR_DARKGREEN,	COLOR_BLACK		} },
		{ { COLOR_WHITE,		COLOR_YELLOW,			COLOR_SANDYBROWN,	COLOR_BROWN		} },
		{ { COLOR_WHITE,		COLOR_ORANGE,			COLOR_RED,			COLOR_BLACK		} },
		{ { COLOR_LIGHTCYAN,	COLOR_CYAN,				COLOR_DARKCYAN,		COLOR_BLACK		} },
		{ { COLOR_WHITE,		COLOR_YELLOW,			COLOR_ORANGE,		COLOR_DARKRED	} },
};

unsigned char emulator_type::numPalettes() {
	return sizeof(palettes) / sizeof(colorpalette_type);
}

void emulator_type::getPalette(unsigned char paletteNum, colorpalette_type& intoColors) {
	memcpy(&intoColors, &palettes[paletteNum], sizeof(colorpalette_type));
}

///////////////////////////////////////////////////////////////////////////////////////////////////
// Save states

int getSaveStateSize(unsigned int& withRAMSize);

static void buildSaveStatePath(char* filepath) {
	strcpy(filepath, "\\\\fls0\\");
	strcat(filepath, emulator.settings.selectedRom);
	if (emulator.settings.saveSlot == 3) {
		char* extension = strrchr(filepath, '.');
		if (extension) *extension = 0;
		strcat(filepath, ".pqu");
	} else {
		filepath[strlen(filepath) - 2 - (cgb.isCGB ? 1 : 0)] = 0;
		if (emulator.settings.saveSlot == 1) strcat(filepath, "p02");
		else if (emulator.settings.saveSlot >= 2) strcat(filepath, "p03");
		else strcat(filepath, "prz");
	}
}

void fillSaveStatePath(unsigned short* pFile) {
	char filepath[256];
	buildSaveStatePath(filepath);
	Bfile_StrToName_ncpy(pFile, filepath, strlen(filepath) + 2);
}

static void fillSaveStateSiblingPath(unsigned short* pFile, const char* suffix) {
	char filepath[256];
	buildSaveStatePath(filepath);
	strcat(filepath, suffix);
	Bfile_StrToName_ncpy(pFile, filepath, strlen(filepath) + 2);
}

static bool saveStateFileExists(const unsigned short* path) {
	int handle = Bfile_OpenFile_OS(path, READ, 0);
	if (handle < 0) return false;
	Bfile_CloseFile_OS(handle);
	return true;
}

static bool saveStateFileHasIdentity(const unsigned short* path, int expectedSize) {
	int handle = Bfile_OpenFile_OS(path, READ, 0);
	if (handle < 0) return false;
	bool valid = Bfile_GetFileSize_OS(handle) == expectedSize;
	unsigned char header[4] = { 0, 0, 0, 0 };
	if (valid) {
		Bfile_ReadFile_OS(handle, header, sizeof(header), -1);
		valid = header[0] == cart[0x14E] && header[1] == cart[0x14F];
	}
	Bfile_CloseFile_OS(handle);
	return valid;
}

static bool writeSaveStateAtomically(const unsigned short* target,
	const unsigned char* data, int size, int expectedSize) {
	unsigned short temporary[256];
	unsigned short recovery[256];
	unsigned short quarantined[256];
	fillSaveStateSiblingPath(temporary, ".tmp");
	fillSaveStateSiblingPath(recovery, ".bak");
	fillSaveStateSiblingPath(quarantined, ".bad");

	Bfile_DeleteEntry(temporary);
	size_t createSize = (size_t)size;
	if (Bfile_CreateEntry_OS(temporary, CREATEMODE_FILE, &createSize)) return false;
	int handle = Bfile_OpenFile_OS(temporary, WRITE, 0);
	if (handle < 0) {
		Bfile_DeleteEntry(temporary);
		return false;
	}

	for (int offset = 0; offset < size; offset += 0x4000) {
		int chunk = size - offset;
		if (chunk > 0x4000) chunk = 0x4000;
		Bfile_WriteFile_OS(handle, data + offset, chunk);
	}
	Bfile_CloseFile_OS(handle);

	// A completed write is not trusted until its exact size and ROM identity
	// can be read back from the temporary file.
	if (!saveStateFileHasIdentity(temporary, expectedSize)) {
		Bfile_DeleteEntry(temporary);
		return false;
	}

	bool targetExists = saveStateFileExists(target);
	bool hadValidTarget = saveStateFileHasIdentity(target, expectedSize);
	bool hadValidRecovery = saveStateFileHasIdentity(recovery, expectedSize);
	bool movedToRecovery = false;
	bool movedToQuarantine = false;

	if (hadValidTarget) {
		// Keep the previous valid generation until the new file is in place.
		Bfile_DeleteEntry(recovery);
		if (Bfile_RenameEntry(target, recovery)) {
			Bfile_DeleteEntry(temporary);
			return false;
		}
		movedToRecovery = true;
	} else if (targetExists && hadValidRecovery) {
		// A valid recovery copy already exists, so the invalid primary can be
		// replaced without sacrificing the last known-good state.
		Bfile_DeleteEntry(target);
	} else if (targetExists) {
		// Preserve an invalid primary for diagnosis rather than deleting the
		// only remaining copy if the replacement commit later fails.
		Bfile_DeleteEntry(quarantined);
		if (Bfile_RenameEntry(target, quarantined)) {
			Bfile_DeleteEntry(temporary);
			return false;
		}
		movedToQuarantine = true;
	}

	if (Bfile_RenameEntry(temporary, target)) {
		if (movedToRecovery) Bfile_RenameEntry(recovery, target);
		else if (movedToQuarantine) Bfile_RenameEntry(quarantined, target);
		Bfile_DeleteEntry(temporary);
		return false;
	}
	return true;
}

bool emulator_type::hasSaveState(int slot) {
	if (slot < 0 || slot > 2 || !settings.selectedRom[0]) return false;
	unsigned char previousSlot = settings.saveSlot;
	settings.saveSlot = (unsigned char)slot;
	unsigned short primary[256];
	unsigned short recovery[256];
	fillSaveStatePath(primary);
	fillSaveStateSiblingPath(recovery, ".bak");
	settings.saveSlot = previousSlot;

	unsigned int ramSize;
	int expectedSize = getSaveStateSize(ramSize);
	return saveStateFileHasIdentity(primary, expectedSize) ||
		saveStateFileHasIdentity(recovery, expectedSize);
}

bool emulator_type::createNamedBackup(int slot, const char* name) {
	if (slot < 0 || slot > 2 || !settings.selectedRom[0] || !name || !name[0]) return false;
	unsigned char previousSlot = settings.saveSlot;
	settings.saveSlot = (unsigned char)slot;
	unsigned short primary[256];
	unsigned short recovery[256];
	fillSaveStatePath(primary);
	fillSaveStateSiblingPath(recovery, ".bak");
	settings.saveSlot = previousSlot;
	unsigned int ramSize = 0;
	unsigned int expectedSize = (unsigned int)getSaveStateSize(ramSize);
	return saveBackupCreateFromState(settings.selectedRom, primary, recovery, name,
		expectedSize, cart[0x14E], cart[0x14F]);
}

bool emulator_type::restoreNamedBackup(int slot, int backupIndex) {
	if (slot < 0 || slot > 2 || backupIndex < 0 || backupIndex >= SAVE_CATALOG_MAX_BACKUPS || !settings.selectedRom[0] || !mbc.romFile) return false;
	unsigned char previousSlot = settings.saveSlot;
	settings.saveSlot = (unsigned char)slot;
	unsigned short primary[256], recovery[256];
	fillSaveStatePath(primary);
	fillSaveStateSiblingPath(recovery, ".bak");
	unsigned int ramSize = 0;
	unsigned int expectedSize = (unsigned int)getSaveStateSize(ramSize);
	bool restored = saveBackupRestore(settings.selectedRom, backupIndex, primary, recovery, expectedSize, cart[0x14E], cart[0x14F]);
	settings.saveSlot = previousSlot;
	if (restored) {
		// A restored state no longer matches the previous slot thumbnail.
		char previewPath[256];
		strcpy(previewPath, "\\\\fls0\\");
		strcat(previewPath, settings.selectedRom);
		char* extension = strrchr(previewPath, '.');
		if (extension) *extension = 0;
		char suffix[5] = { '.', 'p', 'v', (char)('1' + slot), 0 };
		strcat(previewPath, suffix);
		unsigned short nativePreview[256];
		Bfile_StrToName_ncpy(nativePreview, previewPath, strlen(previewPath) + 2);
		Bfile_DeleteEntry(nativePreview);
	}
	return restored;
}

bool emulator_type::hasSaveStateRecovery(int slot) {
	if (slot < 0 || slot > 2 || !settings.selectedRom[0]) return false;
	unsigned char previousSlot = settings.saveSlot;
	settings.saveSlot = (unsigned char)slot;
	unsigned short recovery[256];
	fillSaveStateSiblingPath(recovery, ".bak");
	settings.saveSlot = previousSlot;
	unsigned int ramSize;
	int expectedSize = getSaveStateSize(ramSize);
	return saveStateFileHasIdentity(recovery, expectedSize);
}

static void fillSavePreviewPath(unsigned short* pFile, int slot) {
	char filepath[256];
	strcpy(filepath, "\\\\fls0\\");
	strcat(filepath, emulator.settings.selectedRom);
	char* extension = strrchr(filepath, '.');
	if (extension) *extension = 0;
	if (slot < 0 || slot > 2) return;
	char suffix[5] = { '.', 'p', 'v', (char)('1' + slot), 0 };
	strcat(filepath, suffix);
	Bfile_StrToName_ncpy(pFile, filepath, strlen(filepath) + 2);
}

bool emulator_type::saveStatePreview(int slot) {
	if (slot < 0 || slot > 2 || !settings.selectedRom[0]) return false;
	unsigned short pFile[256];
	fillSavePreviewPath(pFile, slot);
	if (!pausePreviewRom[0] || strcmp(pausePreviewRom, settings.selectedRom) ||
		(!pausePreviewCaptured && (!pausePreviewValid || pausePreviewSlot != slot))) {
		// An in-game F3 save may have no fresh screenshot. Remove an older
		// thumbnail rather than leaving a preview that no longer matches the state.
		Bfile_DeleteEntry(pFile);
		return false;
	}
	int size = sizeof(pausePreview) + sizeof(pausePreviewPalette) + 1;
	int handle = Bfile_OpenFile_OS(pFile, WRITE, 0);
	if (handle < 0) {
		if (Bfile_CreateEntry_OS(pFile, CREATEMODE_FILE, (size_t*)&size)) return false;
		handle = Bfile_OpenFile_OS(pFile, WRITE, 0);
		if (handle < 0) return false;
	}

	unsigned char format = pausePreviewCGB ? 1 : 0;
	Bfile_WriteFile_OS(handle, &format, 1);
	Bfile_WriteFile_OS(handle, pausePreviewPalette, sizeof(pausePreviewPalette));
	Bfile_WriteFile_OS(handle, pausePreview, sizeof(pausePreview));
	Bfile_CloseFile_OS(handle);
	pausePreviewSlot = slot;
	return true;
}

bool emulator_type::loadSaveStatePreview(int slot) {
	if (slot < 0 || slot > 2 || !settings.selectedRom[0]) return false;
	unsigned short pFile[256];
	fillSavePreviewPath(pFile, slot);
	int handle = Bfile_OpenFile_OS(pFile, READ, 0);
	if (handle < 0) { pausePreviewSlot = -1; return false; }
	if (Bfile_GetFileSize_OS(handle) != (int)(sizeof(pausePreview) + sizeof(pausePreviewPalette) + 1)) {
		Bfile_CloseFile_OS(handle);
		pausePreviewSlot = -1;
		return false;
	}

	unsigned char format = 0;
	Bfile_ReadFile_OS(handle, &format, 1, -1);
	Bfile_ReadFile_OS(handle, pausePreviewPalette, sizeof(pausePreviewPalette), -1);
	Bfile_ReadFile_OS(handle, pausePreview, sizeof(pausePreview), -1);
	Bfile_CloseFile_OS(handle);
	pausePreviewCGB = format != 0;
	pausePreviewCaptured = false;
	pausePreviewValid = true;
	pausePreviewSlot = slot;
	strncpy(pausePreviewRom, settings.selectedRom, sizeof(pausePreviewRom) - 1);
	pausePreviewRom[sizeof(pausePreviewRom) - 1] = 0;
	return true;
}

// removing this for now... tend to want the sram to stick around..
#define SAVE_STATE_SRAM 0

int getSaveStateSize(unsigned int& withRAMSize) {
	int spaceNeeded = 4 + sizeof(cpu_type) + sizeof(mbc_state);							// main types
	spaceNeeded += sizeof(wram_perm) + sizeof(wram_gb) + sizeof(oam);					// various permanent work RAMS

	// video and additional work ram based on cgb type
	if (cgb.isCGB) {
		spaceNeeded += sizeof(cgb_type) + 0x4000 + sizeof(cgbworkram_type) * 6;
	} else {
		spaceNeeded += 0x2000;
	}


	withRAMSize = getRAMSize();

#if SAVE_STATE_SRAM
	// we only save state RAMS <= 8 KB to save space
	if (withRAMSize <= 8 * 1024) {
		spaceNeeded += withRAMSize;										// RAM
	}
#endif

	// 4 byte align
	if (spaceNeeded % 4 != 0) {
		spaceNeeded += 4 - (spaceNeeded % 4);
	}

	return spaceNeeded;
}

static void CompatSwaps() {
	EndianSwap(cpu.registers.pc);
	EndianSwap(cpu.registers.sp);
	EndianSwap(cpu.clocks);
	EndianSwap(cpu.div);
	EndianSwap(cpu.divBase);
	EndianSwap(cpu.timer);
	EndianSwap(cpu.timerBase);
	EndianSwap(cpu.timerInterrupt);
	EndianSwap(cpu.gpuTick);
	EndianSwap((unsigned int&)mbc.type);
	EndianSwap((unsigned int&)mbc.ramType);

	if (cgb.isCGB) {
		EndianSwap((unsigned int&)cgb.selectedWRAM);
		EndianSwap((unsigned int&)cgb.selectedVRAM);
		EndianSwap(cgb.dmaSrc);
		EndianSwap(cgb.dmaDest);
		EndianSwap(cgb.dmaLeft);
		EndianSwap(cgb.curPalTarget);
	}
}

void emulator_type::saveQuickState() {
	unsigned char previousSlot = settings.saveSlot;
	settings.saveSlot = 3;
	// The game is already leaving; do not redraw its playfield after writing the
	// automatic state only to replace it immediately with the library screen.
	saveState(false);
	settings.saveSlot = previousSlot;
}

bool emulator_type::loadQuickState() {
	unsigned char previousSlot = settings.saveSlot;
	settings.saveSlot = 3;
	bool loaded = loadState();
	settings.saveSlot = previousSlot;
	return loaded;
}

void emulator_type::saveState(bool refreshScreen) {
#if !TARGET_WINSIM
	// flush DMA before making OS calls
	DmaWaitNext();
#endif

	// Calculate the state size and reuse a persistent staging buffer. Packing
	// the state before writing reduces many small flash-file writes to a few
	// bounded chunks, without changing the on-disk save-state layout.
	unsigned int RAMSize;
	int spaceNeeded = getSaveStateSize(RAMSize);
	static unsigned char* stateBuffer = NULL;
	static int stateBufferCapacity = 0;
	if (stateBufferCapacity < spaceNeeded) {
		unsigned char* replacement = (unsigned char*)malloc(spaceNeeded);
		if (!replacement) return;
		if (stateBuffer) free(stateBuffer);
		stateBuffer = replacement;
		stateBufferCapacity = spaceNeeded;
	}

	unsigned short pFile[256];
	fillSaveStatePath(pFile);

	CompatSwaps();

	unsigned char* output = stateBuffer;
	memcpy(output, &cart[0x14E], 4); output += 4;
	memcpy(output, &cpu, sizeof(cpu_type)); output += sizeof(cpu_type);
	memcpy(output, &mbc, sizeof(mbc_state)); output += sizeof(mbc_state);

	if (cgb.isCGB) {
		memcpy(output, &cgb, sizeof(cgb_type)); output += sizeof(cgb_type);
	}

	memcpy(output, &wram_perm[0], sizeof(wram_perm)); output += sizeof(wram_perm);
	memcpy(output, &wram_gb[0], sizeof(wram_gb)); output += sizeof(wram_gb);

	if (cgb.isCGB) {
		for (int i = 0; i < 6; i++) {
			memcpy(output, cgb_wram[i]->data, 0x1000);
			output += 0x1000;
		}
	}

	if (cgb.isCGB) {
		memcpy(output, &vram[0], 0x4000); output += 0x4000;
	} else {
		memcpy(output, &vram[0], 0x2000); output += 0x2000;
	}

	memcpy(output, &oam[0], sizeof(oam)); output += sizeof(oam);
	int payloadSize = (int)(output - stateBuffer);
	if (payloadSize < spaceNeeded) {
		memset(output, 0, spaceNeeded - payloadSize);
		payloadSize = spaceNeeded;
	}

	// Commit through a temporary file. The previous valid state is retained
	// as a recovery copy until the new payload has been read back and verified.
	bool saved = writeSaveStateAtomically(pFile, stateBuffer, payloadSize, spaceNeeded);

	CompatSwaps();
	if (!saved) {
		mbcFileUpdate();
		if (refreshScreen && screens[curScreen]) screens[curScreen]->postStateChange();
		return;
	}

	// Manual slots get a small companion thumbnail. Quick Resume remains a
	// separate state file and does not create or overwrite manual previews.
	if (settings.saveSlot < 3) saveStatePreview(settings.saveSlot);

	mbcFileUpdate();

	if (refreshScreen && screens[curScreen]) screens[curScreen]->postStateChange();
}

bool emulator_type::loadState() {
#if !TARGET_WINSIM
	// flush DMA before making OS calls
	DmaWaitNext();
	REG_TMU_TSTR &= ~(1 << 1);
#endif

	// calculate space needed for state
	unsigned int RAMSize;
	int spaceNeeded = getSaveStateSize(RAMSize);

	unsigned short pFile[256];
	fillSaveStatePath(pFile);

	int hFile = Bfile_OpenFile_OS(pFile, READ, 0);
	bool primaryValid = hFile >= 0 && Bfile_GetFileSize_OS(hFile) == spaceNeeded;
	unsigned char checkSum[4] = { 0, 0, 0, 0 };
	if (primaryValid) {
		Bfile_ReadFile_OS(hFile, checkSum, sizeof(checkSum), -1);
		primaryValid = checkSum[0] == cart[0x14E] && checkSum[1] == cart[0x14F];
	}
	if (!primaryValid && hFile >= 0) {
		Bfile_CloseFile_OS(hFile);
		hFile = -1;
	}

	if (!primaryValid) {
		// If the active file was interrupted or belongs to another ROM, try
		// the last verified generation without modifying it.
		unsigned short recovery[256];
		fillSaveStateSiblingPath(recovery, ".bak");
		hFile = Bfile_OpenFile_OS(recovery, READ, 0);
		bool recoveryValid = hFile >= 0 && Bfile_GetFileSize_OS(hFile) == spaceNeeded;
		if (recoveryValid) {
			memset(checkSum, 0, sizeof(checkSum));
			Bfile_ReadFile_OS(hFile, checkSum, sizeof(checkSum), -1);
			recoveryValid = checkSum[0] == cart[0x14E] && checkSum[1] == cart[0x14F];
		}
		if (!recoveryValid) {
			if (hFile >= 0) Bfile_CloseFile_OS(hFile);
			mbcFileUpdate();
			return false;
		}
	}

	// switch back to normal speed before continuing (cgb state loading expects it)
	if (cgb.isCGB && cgb.isDouble) {
		cgbSpeedSwitch();
	}

	// write cpu and mbc state (preserve mbc rom file handle)
	int romFile = mbc.romFile;
	Bfile_ReadFile_OS(hFile, &cpu, sizeof(cpu_type), -1);
	Bfile_ReadFile_OS(hFile, &mbc, sizeof(mbc_state), -1);
	mbc.romFile = romFile;

	if (cgb.isCGB) {
		Bfile_ReadFile_OS(hFile, &cgb, sizeof(cgb_type), -1);
	}

	CompatSwaps();

	// write various work rams
	Bfile_ReadFile_OS(hFile, &wram_perm[0], sizeof(wram_perm), -1);
	Bfile_ReadFile_OS(hFile, &wram_gb[0], sizeof(wram_gb), -1);

	if (cgb.isCGB) {
		for (int i = 0; i < 6; i++) {
			Bfile_ReadFile_OS(hFile, cgb_wram[i]->data, 0x1000, -1);
		}
	}

	// video RAM
	if (cgb.isCGB) {
		Bfile_ReadFile_OS(hFile, &vram[0], 0x4000, -1);
	} else {
		Bfile_ReadFile_OS(hFile, &vram[0], 0x2000, -1);
	}

	Bfile_ReadFile_OS(hFile, &oam[0], sizeof(oam), -1);

#if SAVE_STATE_SRAM
	// only write sram for small ram sizes
	if (RAMSize <= 8 * 1024) {
		Bfile_ReadFile_OS(hFile, &sram[0], RAMSize, -1);
	}
#endif

	Bfile_CloseFile_OS(hFile);

	// memory bus controller has to invalidate some stuff, etc
	mbcOnStateLoad();

	mbcFileUpdate();

	// color gameboy needs to fix some stuff too
	if (cgb.isCGB) {
		cgbOnStateLoad();
	} else {
		resolveDMGBGPalette();
		resolveDMGOBJ0Palette();
		resolveDMGOBJ1Palette();
	}

	screens[curScreen]->postStateChange();

	return true;
}
