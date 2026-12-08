#pragma once

#include "cpu.h"
#include "mbc.h"

namespace emu_button {
	enum {
		A = 0,
		B = 1,
		SELECT = 2,
		START = 3,
		RIGHT = 4,
		LEFT = 5,
		UP = 6,
		DOWN = 7,
		STATE_SAVE = 8,
		STATE_LOAD = 9,
		MAX = 10
	};
} 

namespace emu_scale {
	enum {
		NONE = 0,
		FIT_150,
		CROP_200,
		MAX
	};
}

// Emulation settings
#define SETTINGS_VERSION 16 // v1.4.0 complete interface themes
struct emulator_settings {
	int version;
	unsigned int faqOffset;		// faq text offset (top 8 bits are name hash, bottom 24 are actual offset)
	char selectedRom[32];
	unsigned char overclock;
	unsigned char scaleMode;
	unsigned char useCGBColors;
	unsigned char clampSpeed;
	unsigned char keyMap[12];	// padding past emu_button::MAX to make it 4 byte aligned
	char frameSkip;
	unsigned char bgColorPalette;
	unsigned char obj1ColorPalette;
	unsigned char obj2ColorPalette;
	unsigned char sound;
	unsigned char performanceDisplayMode; // 0 = off, 1 = FPS only, 2 = FPS + frame-skip overlay
	unsigned char favoriteCount;
	char favoriteRoms[8][32];
	unsigned char recentCount;
	char recentRoms[5][32];
	unsigned char sortMode; // 0 = name, 1 = recent, 2 = favourites
	unsigned char saveSlot; // 0 = slot 1, 1 = slot 2, 2 = slot 3
	unsigned char libraryView; // 0 = list, 1 = grid
	unsigned char uiAccent; // 0 = mint, 1 = cyan, 2 = gold, 3 = amber
	unsigned char libraryFilter; // 0 = all, 1 = favourites, 2 = recently played
	unsigned char playtimeCount;
	unsigned char uiTheme; // 0 = graphite, 1 = OLED, 2 = classic, 3 = paper
	unsigned char playtimeReserved[2];
	char playtimeRoms[16][32];
	unsigned int playtimeSeconds[16];
	unsigned char profileCount;
	unsigned char profileReserved[3];
	char profileRoms[8][32];
	unsigned char profileValues[8][24];
};

// color palette colors
struct colorpalette_type {
	unsigned short colors[4];
};

extern const unsigned char* bg_menu;
extern const unsigned char* bg_1x1;
extern const unsigned char* bg_fit;
extern const unsigned char* bg_faq;

struct emulator_screen {
	int fKey;

	virtual void setup() {}
	virtual void select() {}
	virtual void deselect() {}
	virtual void postStateChange() {}

	// key press handles
	virtual void handleUp() {}
	virtual void handleDown() {}
	virtual void handleLeft() {}
	virtual void handleRight() {}
	virtual void handleSelect() {}
	virtual void handleF1() {}
	virtual void handleF2() {}
	virtual void handleF3() {}
	virtual void handleF4() {}

protected:
	// helper functions
	static void DrawBG(const char* filename);
	static void DrawBGEmbedded(unsigned char* compressedData);

	// Print a string at the given coordinates
	static void Print(int x, int y, const char* buffer, bool selected, unsigned short color = COLOR_SILVER);

	// Width of the given string in pixels
	static int PrintWidth(const char* buffer);

	// Draws the pause preview (if valid) to the VRAM
	static void DrawPausePreview(int x = 300, int y = 22);

	// Resolve the background (using saved VRAM if possible) with the given compressed background data
	static void ResolveBG(const unsigned char* data);
};

// The main emulator object
// Maintains the state of the emulator but the individual components remain independent
struct emulator_type {
	emulator_settings settings;

	// menu
	int curScreen;
	emulator_screen* screens[6];

	// Pause preview: DMG pixels are packed 4 bpp; CGB pixels use palette indices.
	unsigned char pausePreview[80 * 72];
	unsigned short pausePreviewPalette[64];
	bool pausePreviewValid;
	bool pausePreviewCaptured;
	bool pausePreviewCGB;
	int pausePreviewSlot; // -1 for a fresh gameplay capture, otherwise 0-2
	char pausePreviewRom[64];

	// overall application
	void startUp();
	void run();
	void shutDown();

	// options display and handling
	bool loadSettings();			// returns false if not found
	void saveSettings();
	void defaultSettings();
	bool hasGameProfile(const char* filename);
	bool saveGameProfile(const char* filename);
	bool applyGameProfile(const char* filename);
	bool hasSaveState(int slot);
	bool hasSaveStateRecovery(int slot);
	bool createNamedBackup(int slot, const char* name);
	bool restoreNamedBackup(int slot, int backupIndex);
	bool saveStatePreview(int slot);
	bool loadSaveStatePreview(int slot);

	// load the given rom filename, returns false on error (unsupported MBC, etc)
	bool loadRom(const char* filename);

	// handling currently loaded rom
	void bootLoadedRom();			// boots loaded rom from 0x100 address and reset Gameboy state
	void saveState(bool refreshScreen = true);
	void saveQuickState();
	bool loadQuickState();
	bool loadState();				// returns true if a state was found

	bool isCGBRomLoaded();

	// custom color palettes
	static unsigned char numPalettes();
	static void getPalette(unsigned char paletteNum, colorpalette_type& intoColors);

	void tryScreenChange(int targetFKey);
};

extern emulator_type emulator;

// UI accent palette helpers.
unsigned short getUIAccentColor();
unsigned short getUISelectionColor();
const char* getUIAccentName();
unsigned char getUIAccentCount();
unsigned short getUIBackgroundColor();
unsigned short getUIHeaderColor();
unsigned short getUIPanelColor();
unsigned short getUICardColor();
unsigned short getUIBorderColor();
unsigned short getUITextColor();
unsigned short getUISecondaryTextColor();
unsigned short getUIWarningColor();
const char* getUIThemeName();
unsigned char getUIThemeCount();

// sound channel inits come from writes to bit 7 of certain IO mem regs
void sndChannelInit(int channelNum);

// called on rom start up to initialize sound registers
void sndStartup();

// called from emulator (once per frame, so not quite every 1/64th of a second) to emulate register updates when sound emulation is turned off
void sndInactiveFrame();