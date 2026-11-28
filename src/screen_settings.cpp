#include "platform.h"
#include "keys.h"

#include "screen_settings.h"
#include "ptune2_simple/Ptune2_direct.h"

enum settings_category {
	CATEGORY_PERFORMANCE = 0,
	CATEGORY_DISPLAY,
	CATEGORY_CONTROLS,
	CATEGORY_AUDIO,
	CATEGORY_SYSTEM,
	CATEGORY_COUNT
};

static const char* categoryNames[CATEGORY_COUNT] = {
	"PERF", "DISPLAY", "CONTROLS", "AUDIO", "SYSTEM"
};

struct option_type {
	const char* name;
	int type; // 0 = toggle, 1 = keys, 2 = frameskip, 3 = color, 4 = scale, 9 = accent, 11 = performance display, 12 = theme
	int category;
	void* addr;
	bool disabled;
	bool noCGB;
};

static option_type options[] = {
	{ "Overclock", 0, CATEGORY_PERFORMANCE, &emulator.settings.overclock, false, false },
	{ "Clamp Speed", 0, CATEGORY_PERFORMANCE, &emulator.settings.clampSpeed, false, false },
	{ "Frameskip", 2, CATEGORY_PERFORMANCE, &emulator.settings.frameSkip, false, false },
	{ "Fit To Screen", 4, CATEGORY_DISPLAY, &emulator.settings.scaleMode, false, false },
	{ "CGB Colors", 0, CATEGORY_DISPLAY, &emulator.settings.useCGBColors, false, false },
	{ "BG Colors", 3, CATEGORY_DISPLAY, &emulator.settings.bgColorPalette, false, false },
	{ "Sprite 1 Colors", 3, CATEGORY_DISPLAY, &emulator.settings.obj1ColorPalette, false, false },
	{ "Sprite 2 Colors", 3, CATEGORY_DISPLAY, &emulator.settings.obj2ColorPalette, false, false },
	{ "Map Keys", 1, CATEGORY_CONTROLS, NULL, false, false },
	{ "Sound", 0, CATEGORY_AUDIO, &emulator.settings.sound, false, false },
	{ "Performance Display", 11, CATEGORY_SYSTEM, &emulator.settings.performanceDisplayMode, false, false },
	{ "Save State Slot", 5, CATEGORY_SYSTEM, &emulator.settings.saveSlot, false, false },
	{ "Save Game Profile", 6, CATEGORY_SYSTEM, NULL, false, false },
	{ "Apply Game Profile", 7, CATEGORY_SYSTEM, NULL, false, false },
	{ "Save State Manager", 8, CATEGORY_SYSTEM, NULL, false, false },
	{ "Accent Colour", 9, CATEGORY_SYSTEM, &emulator.settings.uiAccent, false, false },
	{ "Library Filter", 10, CATEGORY_SYSTEM, &emulator.settings.libraryFilter, false, false },
	{ "Interface Theme", 12, CATEGORY_SYSTEM, &emulator.settings.uiTheme, false, false },
};

static inline int NumOptions() {
	return sizeof(options) / sizeof(option_type);
}

static int categoryOptionCount(int category) {
	int count = 0;
	for (int i = 0; i < NumOptions(); i++) {
		if (options[i].category == category && !options[i].noCGB) count++;
	}
	return count;
}

static int categoryOptionIndex(int category, int row) {
	for (int i = 0; i < NumOptions(); i++) {
		if (options[i].category == category && !options[i].noCGB) {
			if (row == 0) return i;
			row--;
		}
	}
	return -1;
}

static int firstEnabledOption(int category) {
	int count = categoryOptionCount(category);
	for (int row = 0; row < count; row++) {
		int index = categoryOptionIndex(category, row);
		if (index >= 0 && !options[index].disabled) return row;
	}
	return 0;
}

void screen_settings::setup() {
	curOption = 0;
	curCategory = CATEGORY_PERFORMANCE;
}

void screen_settings::select() {
	ResolveBG(bg_menu);
	DrawPausePreview();

	for (int i = 0; i < NumOptions(); i++) {
		options[i].disabled = false;
		options[i].noCGB = false;
	}

	// Ptune2 must not be called on CG50 devices, even just to query its setting.
	bool supportsPtune = getDeviceType() == DT_CG20;
	int currentPtuneSetting = supportsPtune ? Ptune2_GetSetting() : PT2_DEFAULT;
	options[0].disabled = !supportsPtune || currentPtuneSetting != PT2_DEFAULT;
	int profileCount = emulator.settings.profileCount > 8 ? 8 : emulator.settings.profileCount;
	options[12].disabled = !emulator.settings.selectedRom[0] ||
		(!emulator.hasGameProfile(emulator.settings.selectedRom) && profileCount >= 8);
	options[13].disabled = !emulator.hasGameProfile(emulator.settings.selectedRom);
	options[14].disabled = !emulator.settings.selectedRom[0];
	options[15].disabled = false;
	options[16].disabled = false;
	options[17].disabled = false;

	if (emulator.isCGBRomLoaded()) {
		options[4].noCGB = true;
		options[5].noCGB = true;
		options[6].noCGB = true;
		options[7].noCGB = true;
	}

	curOption = firstEnabledOption(curCategory);
	drawOptions();
}

void screen_settings::deselect() {
	emulator.saveSettings();
}

void screen_settings::drawOptions() {
	ResolveBG(bg_menu);
	EnableStatusArea(3);

	display_fill header;
	header.x1 = 0; header.x2 = 383; header.y1 = 0; header.y2 = 39; header.mode = 1;
	Bdisp_AreaClr(&header, 1, getUIHeaderColor());
	display_fill accent;
	accent.x1 = 0; accent.x2 = 383; accent.y1 = 38; accent.y2 = 41; accent.mode = 1;
	Bdisp_AreaClr(&accent, 1, getUIAccentColor());
	Print(12, 4, "PRIZMGBC", true, getUITextColor());
	Print(12, 22, "SETTINGS", false, getUIAccentColor());
	Print(310, 13, "v1.4.0", false, getUIAccentColor());

	const int tabX[CATEGORY_COUNT] = { 4, 80, 156, 232, 308 };
	const int tabW[CATEGORY_COUNT] = { 72, 72, 72, 72, 72 };
	for (int i = 0; i < CATEGORY_COUNT; i++) {
		if (i == curCategory) {
			display_fill tab;
			tab.x1 = tabX[i]; tab.x2 = tabX[i] + tabW[i];
			tab.y1 = 48; tab.y2 = 68; tab.mode = 1;
			Bdisp_AreaClr(&tab, 1, getUISelectionColor());
			Print(tabX[i] + (tabW[i] - PrintWidth(categoryNames[i])) / 2, 53, categoryNames[i], true, getUIAccentColor());
		} else {
			Print(tabX[i] + (tabW[i] - PrintWidth(categoryNames[i])) / 2, 53, categoryNames[i], false, getUISecondaryTextColor());
		}
	}

	display_fill panel;
	panel.x1 = 7; panel.x2 = 376; panel.y1 = 76; panel.y2 = 189; panel.mode = 1;
	Bdisp_AreaClr(&panel, 1, getUIPanelColor());
	Print(17, 81, categoryNames[curCategory], true, getUIAccentColor());
	char optionCountText[20];
	int count = categoryOptionCount(curCategory);
	sprintf(optionCountText, "%d OPTIONS", count);
	Print(345 - PrintWidth(optionCountText), 82, optionCountText, false, getUISecondaryTextColor());
	display_fill panelRule;
	panelRule.x1 = 16; panelRule.x2 = 367; panelRule.y1 = 92; panelRule.y2 = 93; panelRule.mode = 1;
	Bdisp_AreaClr(&panelRule, 1, getUIBorderColor());

	for (int row = 0; row < count; row++) {
		int index = categoryOptionIndex(curCategory, row);
		if (index < 0) continue;
		bool selected = row == curOption;

		// The System page has eight actions. Use a balanced two-column layout
		// rather than squeezing eight rows into the same narrow vertical list.
		if (curCategory == CATEGORY_SYSTEM) {
			int column = row >= 4 ? 1 : 0;
			int localRow = row % 4;
			int x1 = column ? 196 : 11;
			int x2 = column ? 372 : 187;
			int labelX = column ? 204 : 20;
			int valueRight = column ? 364 : 179;
			int y = 101 + localRow * 21;

			if (selected) {
				display_fill highlight;
				highlight.x1 = x1; highlight.x2 = x2;
				highlight.y1 = y - 3; highlight.y2 = y + 14; highlight.mode = 1;
				Bdisp_AreaClr(&highlight, 1, getUISelectionColor());
				display_fill marker;
				marker.x1 = x1; marker.x2 = x1 + 3;
				marker.y1 = y - 3; marker.y2 = y + 14; marker.mode = 1;
				Bdisp_AreaClr(&marker, 1, getUIAccentColor());
			}

			Print(labelX, y, options[index].name, selected,
				options[index].disabled ? getUISecondaryTextColor() : getUITextColor());

			const char* value = "";
			char valueBuffer[32];
			switch (options[index].type) {
				case 5: {
					unsigned char slot = *((unsigned char*)options[index].addr);
					sprintf(valueBuffer, "SLOT %d", (slot < 3 ? slot : 0) + 1);
					value = valueBuffer;
					break;
				}
				case 6: value = "SAVE"; break;
				case 7:
					value = emulator.hasGameProfile(emulator.settings.selectedRom) ? "AVAILABLE" : "NONE";
					break;
				case 8: value = "OPEN"; break;
				case 9: value = getUIAccentName(); break;
				case 10: {
					const char* filters[] = { "ALL", "FAVOURITES", "RECENT", "UNPLAYED", "GAME BOY COLOR", "COMPRESSED" };
					unsigned char filter = emulator.settings.libraryFilter;
					value = filters[filter < 6 ? filter : 0];
					break;
				}
				case 11: {
					const char* modes[] = { "OFF", "FPS", "OVERLAY" };
					unsigned char mode = emulator.settings.performanceDisplayMode;
					value = modes[mode < 3 ? mode : 0];
					break;
				}
				case 12: value = getUIThemeName(); break;
			}
			int valueWidth = PrintWidth(value);
			Print(valueRight - valueWidth, y, value, selected,
				options[index].disabled ? getUISecondaryTextColor() : getUIAccentColor());
			if (options[index].type == 9) {
				display_fill swatch;
				swatch.x1 = valueRight - 13; swatch.x2 = valueRight;
				swatch.y1 = y - 1; swatch.y2 = y + 11; swatch.mode = 1;
				Bdisp_AreaClr(&swatch, 1, getUIAccentColor());
			}
			continue;
		}

		int y = 100 + row * 18;
		if (selected) {
			display_fill highlight;
			highlight.x1 = 11; highlight.x2 = 372;
			highlight.y1 = y - 2; highlight.y2 = y + 11; highlight.mode = 1;
			Bdisp_AreaClr(&highlight, 1, getUISelectionColor());
			display_fill marker;
			marker.x1 = 11; marker.x2 = 14;
			marker.y1 = y - 2; marker.y2 = y + 11; marker.mode = 1;
			Bdisp_AreaClr(&marker, 1, getUIAccentColor());
		}

		Print(21, y, options[index].name, selected,
			options[index].disabled ? getUISecondaryTextColor() : getUITextColor());

		if (options[index].type == 0) {
			unsigned char isOn = *((unsigned char*)options[index].addr);
			const char* toggleText = (index == 0 && options[index].disabled)
				? "CG20 ONLY" : (isOn ? "ON" : "OFF");
			Print(294, y, toggleText, selected,
				options[index].disabled ? getUISecondaryTextColor() : (isOn ? getUIAccentColor() : getUISecondaryTextColor()));
		} else if (options[index].type == 1) {
			char bindText[16];
			sprintf(bindText, "%d BOUND", emu_button::MAX);
			Print(286, y, bindText, selected, getUIAccentColor());
		} else if (options[index].type == 2) {
			char skip = *((char*)options[index].addr);
			if (skip == -1) Print(315, y, "AUTO", selected, getUIAccentColor());
			else {
				char buffer[8];
				sprintf(buffer, "%d", skip);
				Print(315, y, buffer, selected, getUIAccentColor());
			}
		} else if (options[index].type == 3) {
			colorpalette_type pal;
			emulator.getPalette(*((unsigned char*)options[index].addr), pal);
			for (int j = 0; j < 4; j++) {
				display_fill swatch;
				swatch.x1 = 306 + 16 * j; swatch.x2 = swatch.x1 + 12;
				swatch.y1 = y - 1; swatch.y2 = y + 11; swatch.mode = 1;
				Bdisp_AreaClr(&swatch, 1, pal.colors[j]);
			}
		} else if (options[index].type == 4) {
			unsigned char opt = *((unsigned char*)options[index].addr);
			const char* modes[] = { "1X", "FIT 1.5X", "2X CROP" };
			Print(286, y, modes[opt < emu_scale::MAX ? opt : 0], selected, getUIAccentColor());
		}
	}

	display_fill footer;
	footer.x1 = 0; footer.x2 = 383; footer.y1 = 192; footer.y2 = 215; footer.mode = 1;
	Bdisp_AreaClr(&footer, 1, getUIHeaderColor());
	Print(9, 198, "LEFT/RIGHT: TAB", false, getUISecondaryTextColor());
	Print(143, 198, "UP/DOWN: OPTION", false, getUIAccentColor());
	Print(286, 198, "EXE: CHANGE", false, getUISecondaryTextColor());
	DrawFrame(0);
}

static const char* keyName[] = {
	"A", "B", "Select", "Start", "Right", "Left", "Up", "Down", "Save State", "Load State"
};

unsigned char getCurrentKey(bool wait = true) {
	unsigned char keyPressed = 0;
	do {
		for (unsigned int c = 25; c <= 79; c++) {
			if (c % 10 == 0 || c == 34) continue;
			if (keyDown_fast(c)) {
				keyPressed = c;
				while (keyDown_fast(keyPressed)) {}
				break;
			}
		}
	} while (keyPressed == 0 && wait);
	OS_InnerWait_ms(10);
	return keyPressed;
}

static const char* getMappedKeyLabel(unsigned char code) {
	switch (code) {
		case 78: return "SHIFT";
		case 68: return "OPTN";
		case 59: return "F3";
		case 49: return "F4";
		case 39: return "F5";
		case 29: return "F6";
		case 27: return "RIGHT";
		case 38: return "LEFT";
		case 28: return "UP";
		case 37: return "DOWN";
		case 43: return "S";
		case 25: return "L";
		case 48: return "MENU";
		default: return NULL;
	}
}

void screen_settings::drawCurrentKeyMap(int selected) {
	ResolveBG(bg_menu);
	EnableStatusArea(3);
	display_fill header;
	header.x1 = 0; header.x2 = 383; header.y1 = 0; header.y2 = 43; header.mode = 1;
	Bdisp_AreaClr(&header, 1, getUIHeaderColor());
	display_fill accent;
	accent.x1 = 0; accent.x2 = 383; accent.y1 = 42; accent.y2 = 45; accent.mode = 1;
	Bdisp_AreaClr(&accent, 1, getUIAccentColor());
	Print(12, 5, "PRIZMGBC", true, getUITextColor());
	Print(12, 24, "CONTROLS / KEY MAPPING", false, getUIAccentColor());
	Print(300, 15, "v1.4.0", false, getUIAccentColor());
	Print(14, 177, emulator.settings.selectedRom[0] ?
		(emulator.hasGameProfile(emulator.settings.selectedRom) ? "GAME PROFILE SAVED" : "NO GAME PROFILE SAVED") :
		"GLOBAL CONTROL MAPPING", false, getUISecondaryTextColor());

	for (int i = 0; i < emu_button::MAX; i++) {
		int column = i / 5;
		int row = i % 5;
		int x = column ? 202 : 14;
		int y = 57 + row * 25;
		if (i == selected) {
			display_fill highlight;
			highlight.x1 = x - 4; highlight.x2 = x + 175;
			highlight.y1 = y - 3; highlight.y2 = y + 16; highlight.mode = 1;
			Bdisp_AreaClr(&highlight, 1, getUISelectionColor());
		}
		Print(x, y, keyName[i], i == selected, getUITextColor());
		const char* keyLabel = getMappedKeyLabel(emulator.settings.keyMap[i]);
		char keyText[20];
		if (keyLabel) strcpy(keyText, keyLabel);
		else sprintf(keyText, "KEY %02u", emulator.settings.keyMap[i]);
		Print(x + 112, y, keyText, true, getUIAccentColor());
	}
	display_fill footer;
	footer.x1 = 0; footer.x2 = 383; footer.y1 = 192; footer.y2 = 215; footer.mode = 1;
	Bdisp_AreaClr(&footer, 1, getUIHeaderColor());
	Print(8, 198, "UP/DN SELECT", false, getUISecondaryTextColor());
	Print(130, 198, "EXE CHANGE", false, getUIAccentColor());
	Print(237, 198, "F1 RESET", false, getUIWarningColor());
	Print(320, 198, "MENU BACK", false, getUISecondaryTextColor());
	DrawFrame(0);
}

void screen_settings::editKeys() {
	int selected = 0;
	for (;;) {
		drawCurrentKeyMap(selected);
		int key = 0;
		GetKey(&key);

		if (key == KEY_CTRL_UP) {
			selected = (selected + emu_button::MAX - 1) % emu_button::MAX;
		} else if (key == KEY_CTRL_DOWN) {
			selected = (selected + 1) % emu_button::MAX;
		} else if (key == KEY_CTRL_MENU || key == KEY_CTRL_EXIT) {
			return;
		} else if (key == KEY_CTRL_F1) {
			static const unsigned char defaults[emu_button::MAX] = {
				78, 68, 39, 29, 27, 38, 28, 37, 59, 49
			};
			memcpy(emulator.settings.keyMap, defaults, sizeof(defaults));
			emulator.saveSettings();
		} else if (key == KEY_CTRL_EXE || key == KEY_CTRL_SHIFT) {
			getCurrentKey(false);
			display_fill prompt;
			prompt.x1 = 55; prompt.x2 = 328; prompt.y1 = 82; prompt.y2 = 137; prompt.mode = 1;
			Bdisp_AreaClr(&prompt, 1, getUIPanelColor());
			const char* promptText = "PRESS A NEW KEY";
			Print(192 - PrintWidth(promptText) / 2, 94, promptText, true, getUITextColor());
			Print(192 - PrintWidth(keyName[selected]) / 2, 114, keyName[selected], true, getUIAccentColor());
			Bdisp_PutDisp_DD();
			unsigned char newKey = getCurrentKey();
			if (newKey != 48) {
				// Keep physical key mappings unique. If the requested key is already
				// assigned, swap the previous mapping back to the other action.
				int duplicate = -1;
				for (int i = 0; i < emu_button::MAX; i++) {
					if (i != selected && emulator.settings.keyMap[i] == newKey) {
						duplicate = i;
						break;
					}
				}
				unsigned char oldKey = emulator.settings.keyMap[selected];
				if (duplicate >= 0) emulator.settings.keyMap[duplicate] = oldKey;
				emulator.settings.keyMap[selected] = newKey;
				emulator.saveSettings();
			}
		}
	}
}

void screen_settings::moveCategory(int direction) {
	curCategory = (curCategory + CATEGORY_COUNT + direction) % CATEGORY_COUNT;
	curOption = firstEnabledOption(curCategory);
	ResolveBG(bg_menu);
	DrawPausePreview();
	drawOptions();
}

void screen_settings::handleLeft() {
	moveCategory(-1);
}

void screen_settings::handleRight() {
	moveCategory(1);
}

void screen_settings::handleUp() {
	int count = categoryOptionCount(curCategory);
	if (!count) return;
	for (int attempt = 0; attempt < count; attempt++) {
		curOption = (curOption + count - 1) % count;
		int index = categoryOptionIndex(curCategory, curOption);
		if (index >= 0 && !options[index].disabled) break;
	}
	ResolveBG(bg_menu);
	DrawPausePreview();
	drawOptions();
}

void screen_settings::handleDown() {
	int count = categoryOptionCount(curCategory);
	if (!count) return;
	for (int attempt = 0; attempt < count; attempt++) {
		curOption = (curOption + 1) % count;
		int index = categoryOptionIndex(curCategory, curOption);
		if (index >= 0 && !options[index].disabled) break;
	}
	ResolveBG(bg_menu);
	DrawPausePreview();
	drawOptions();
}

void screen_settings::handleSelect() {
	int index = categoryOptionIndex(curCategory, curOption);
	if (index < 0 || options[index].disabled) return;
	bool persistInterfaceChoice = options[index].type == 9 || options[index].type == 12;

	switch (options[index].type) {
		case 0: {
			unsigned char* isOn = (unsigned char*)options[index].addr;
			*isOn = 1 - *isOn;
			break;
		}
		case 1:
			editKeys();
			break;
		case 2: {
			char* skip = (char*)options[index].addr;
			(*skip)++;
			if (*skip == 5) *skip = -1;
			break;
		}
		case 3: {
			unsigned char* palette = (unsigned char*)options[index].addr;
			*palette = ((*palette) + 1) % emulator.numPalettes();
			emulator.settings.useCGBColors = false;
			break;
		}
		case 4: {
			unsigned char* opt = (unsigned char*)options[index].addr;
			*opt = ((*opt) + 1) % emu_scale::MAX;
			break;
		}
		case 5: {
			unsigned char* slot = (unsigned char*)options[index].addr;
			*slot = ((*slot) + 1) % 3;
			break;
		}
		case 6:
			if (emulator.saveGameProfile(emulator.settings.selectedRom)) options[13].disabled = false;
			break;
		case 7:
			emulator.applyGameProfile(emulator.settings.selectedRom);
			break;
		case 8:
			emulator.tryScreenChange(4);
			return;
		case 9: {
			unsigned char* accent = (unsigned char*)options[index].addr;
			*accent = ((*accent) + 1) % getUIAccentCount();
			break;
		}
		case 10: {
			unsigned char* filter = (unsigned char*)options[index].addr;
			*filter = ((*filter) + 1) % 6;
			break;
		}
		case 11: {
			unsigned char* mode = (unsigned char*)options[index].addr;
			*mode = ((*mode) + 1) % 3;
			break;
		}
		case 12: {
			unsigned char* theme = (unsigned char*)options[index].addr;
			*theme = ((*theme) + 1) % getUIThemeCount();
			break;
		}
	}

	// Commit theme and accent changes immediately. This avoids losing a visual
	// preference if the add-in is exited before the settings screen is closed.
	if (persistInterfaceChoice) emulator.saveSettings();

	ResolveBG(bg_menu);
	DrawPausePreview();
	drawOptions();
}
