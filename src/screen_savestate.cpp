#include "platform.h"
#include "screen_savestate.h"
#include "screen_play.h"
#include "memory.h"
#include "savestate_storage.h"

static int backupEntryAt(const save_backup_catalog* catalog, int ordinal) {
	if (!catalog || ordinal < 0) return -1;
	int seen = 0;
	for (int i = 0; i < SAVE_CATALOG_MAX_BACKUPS; i++) {
		if (!catalog->entries[i].used) continue;
		if (seen++ == ordinal) return i;
	}
	return -1;
}

void screen_savestate::setup() {
	selectedSlot = 0;
	selectedBackup = 0;
	backupView = false;
	statusMessage[0] = 0;
}

bool screen_savestate::hasActiveGame() {
	screen_play* play = (screen_play*)emulator.screens[2];
	return play && play->loadedROM[0] &&
		!strcmp(play->loadedROM, emulator.settings.selectedRom) &&
		mbc.romFile != 0;
}

void screen_savestate::loadSelectedPreview() {
	// A saved slot's own thumbnail always takes priority. The previous order
	// showed the same fresh MENU-exit frame for every slot, hiding whether
	// slot-specific previews had actually been written.
	if (hasActiveGame() && emulator.hasSaveState(selectedSlot) && emulator.loadSaveStatePreview(selectedSlot)) return;

	// If this slot has no stored thumbnail yet, show the current session frame
	// as a useful preview for the next manual save.
	if (emulator.pausePreviewCaptured && emulator.pausePreviewRom[0] &&
		!strcmp(emulator.pausePreviewRom, emulator.settings.selectedRom)) {
		emulator.pausePreviewValid = true;
		emulator.pausePreviewSlot = -1;
		return;
	}
	emulator.pausePreviewValid = false;
	emulator.pausePreviewSlot = -1;
}

void screen_savestate::select() {
	selectedSlot = emulator.settings.saveSlot < 3 ? emulator.settings.saveSlot : 0;
	loadSelectedPreview();
	draw();
}

int screen_savestate::selectedBackupEntryIndex() {
	save_backup_catalog catalog;
	if (!saveBackupCatalogLoad(emulator.settings.selectedRom, &catalog)) return -1;
	return backupEntryAt(&catalog, selectedBackup);
}

bool screen_savestate::promptBackupName(char* name, unsigned int capacity, const char* title) {
	if (!name || capacity < 2) return false;
	unsigned int length = 0;
	name[0] = 0;
	while (true) {
		ResolveBG(bg_menu);
		Print(18, 62, title ? title : "BACKUP NAME", false, getUIAccentColor());
		Print(18, 88, "TYPE A NAME, EXE TO SAVE", false, getUITextColor());
		Print(18, 116, name, true, getUIAccentColor());
		Print(18, 160, "DEL: ERASE   EXIT: CANCEL", false, getUISecondaryTextColor());
		DrawFrame(0);
		int key = 0;
		GetKey(&key);
		if (key == KEY_CTRL_EXIT) return false;
		if (key == KEY_CTRL_EXE) return length > 0;
		if (key == KEY_CTRL_DEL) { if (length) name[--length] = 0; continue; }
		char ch = 0;
		if (key >= KEY_CHAR_A && key <= KEY_CHAR_Z) ch = (char)key;
		else if (key >= KEY_CHAR_0 && key <= KEY_CHAR_9) ch = (char)key;
		else if (key == KEY_CHAR_SPACE) ch = ' ';
		else if (key == KEY_CHAR_MINUS) ch = '-';
		else if (key == KEY_CHAR_PLUS) ch = '_';
		if (ch && length + 1 < capacity) { name[length++] = ch; name[length] = 0; }
	}
}

void screen_savestate::postStateChange() {
	draw();
}

void screen_savestate::draw() {
	ResolveBG(bg_menu);
	EnableStatusArea(3);

	display_fill header;
	header.x1 = 0; header.x2 = 383; header.y1 = 0; header.y2 = 43; header.mode = 1;
	Bdisp_AreaClr(&header, 1, getUIHeaderColor());
	display_fill accent;
	accent.x1 = 0; accent.x2 = 383; accent.y1 = 42; accent.y2 = 45; accent.mode = 1;
	Bdisp_AreaClr(&accent, 1, getUIAccentColor());
	Print(12, 5, "PRIZMGBC", true, getUITextColor());
	Print(12, 24, "SAVE STATE MANAGER", false, getUIAccentColor());
	Print(270, 5, "v1.6.0 DEV", false, getUIAccentColor());

	display_fill panel;
	panel.x1 = 8; panel.x2 = 375; panel.y1 = 54; panel.y2 = 184; panel.mode = 1;
	Bdisp_AreaClr(&panel, 1, getUIPanelColor());

	bool active = hasActiveGame();
	unsigned int freeBytes = 0;
	char freeText[24];
	if (backupView && saveBackupGetFreeSpace(&freeBytes)) {
		sprintf(freeText, "FREE %u KB", freeBytes / 1024);
		Print(272, 62, freeText, false, getUISecondaryTextColor());
	}
	if (!backupView) {
		Print(20, 62, "CURRENT GAME", false, getUIAccentColor());
		Print(20, 80, emulator.settings.selectedRom[0] ? emulator.settings.selectedRom : "NO GAME SELECTED", true, getUITextColor());
		Print(20, 99, active ? "GAME STATE IS LOADED" : "LOAD A GAME BEFORE USING SLOTS", false,
			active ? getUIAccentColor() : getUIWarningColor());
	}

	save_backup_catalog backupCatalog;
	memset(&backupCatalog, 0, sizeof(backupCatalog));
	unsigned char backupCount = 0;
	if (emulator.settings.selectedRom[0] &&
		saveBackupCatalogLoad(emulator.settings.selectedRom, &backupCatalog))
		backupCount = backupCatalog.count;
	char backupText[32];
	sprintf(backupText, "NAMED BACKUPS: %d / %d", backupCount, SAVE_CATALOG_MAX_BACKUPS);
	if (!backupView) Print(20, 108, backupText, false, getUISecondaryTextColor());

	if (!backupView) {
		for (int i = 0; i < 3; i++) {
			int y = 124 + i * 17;
			if (i == selectedSlot) {
				display_fill highlight;
				highlight.x1 = 15; highlight.x2 = 258; highlight.y1 = y - 3; highlight.y2 = y + 13; highlight.mode = 1;
				Bdisp_AreaClr(&highlight, 1, getUISelectionColor());
				display_fill marker;
				marker.x1 = 15; marker.x2 = 18; marker.y1 = y - 3; marker.y2 = y + 13; marker.mode = 1;
				Bdisp_AreaClr(&marker, 1, getUIAccentColor());
			}
			char slotText[24];
			sprintf(slotText, "SLOT %d", i + 1);
			Print(25, y, slotText, i == selectedSlot, getUITextColor());
			bool saved = active && emulator.hasSaveState(i);
			bool recovery = active && emulator.hasSaveStateRecovery(i);
			Print(193, y, recovery ? "RECOVERY" : (saved ? "SAVED" : (active ? "EMPTY" : "N/A")), false,
				recovery ? getUIWarningColor() : (saved ? getUIAccentColor() : getUISecondaryTextColor()));
		}

		Print(280, 62, "SLOT PREVIEW", false, getUIAccentColor());
		display_fill previewBorder;
		previewBorder.x1 = 277; previewBorder.x2 = 363;
		previewBorder.y1 = 73; previewBorder.y2 = 151; previewBorder.mode = 1;
		Bdisp_AreaClr(&previewBorder, 1, getUIBorderColor());
		display_fill previewCanvas;
		previewCanvas.x1 = 279; previewCanvas.x2 = 361;
		previewCanvas.y1 = 75; previewCanvas.y2 = 149; previewCanvas.mode = 1;
		Bdisp_AreaClr(&previewCanvas, 1, getUICardColor());
		if (emulator.pausePreviewValid &&
			!strcmp(emulator.pausePreviewRom, emulator.settings.selectedRom)) {
			DrawPausePreview(280, 76);
		} else {
			Print(289, 108, "NO PREVIEW", false, getUISecondaryTextColor());
		}
	} else {
		Print(20, 62, "BACKUP LIBRARY", false, getUIAccentColor());
		Print(20, 80, "NAME", false, getUISecondaryTextColor());
		Print(210, 80, "TIME", false, getUISecondaryTextColor());
		Print(290, 80, "SIZE", false, getUISecondaryTextColor());
		int visible = 5;
		int firstVisible = selectedBackup >= visible ? selectedBackup - visible + 1 : 0;
		for (int row = 0; row < visible; row++) {
			int ordinal = firstVisible + row;
			int index = backupEntryAt(&backupCatalog, ordinal);
			int y = 99 + row * 15;
			if (index >= 0) {
				const save_catalog_entry* entry = &backupCatalog.entries[index];
				if (ordinal == selectedBackup) {
					display_fill highlight;
					highlight.x1 = 15; highlight.x2 = 365; highlight.y1 = y - 3; highlight.y2 = y + 11; highlight.mode = 1;
					Bdisp_AreaClr(&highlight, 1, getUISelectionColor());
				}
				char sizeText[20];
				char timeText[8];
				sprintf(sizeText, "%u KB", (entry->payloadSize + 1023) / 1024);
				if (entry->timestamp > 0 && entry->timestamp <= 86400) {
					unsigned int seconds = entry->timestamp - 1;
					sprintf(timeText, "%02u:%02u", seconds / 3600, (seconds / 60) % 60);
				} else strcpy(timeText, "--:--");
				Print(24, y, entry->name, ordinal == selectedBackup, getUITextColor());
				Print(210, y, timeText, false, getUISecondaryTextColor());
				Print(290, y, sizeText, false, getUISecondaryTextColor());
				const char* integrity = "UNCHECKED";
				if (active && ordinal == selectedBackup && !statusMessage[0]) {
					save_backup_status state = saveBackupInspect(emulator.settings.selectedRom, index, cart[0x14E], cart[0x14F]);
					integrity = state == SAVE_BACKUP_VALID ? "VALID" : (state == SAVE_BACKUP_MISSING ? "MISSING" : "INVALID");
				}
				if (ordinal == selectedBackup) Print(24, 178, integrity, false, integrity[0] == 'V' ? getUIAccentColor() : getUIWarningColor());
			}
		}
		if (!backupCatalog.count) Print(24, 112, "NO NAMED BACKUPS", false, getUISecondaryTextColor());
	}

	display_fill footer;
	footer.x1 = 0; footer.x2 = 383; footer.y1 = 192; footer.y2 = 215; footer.mode = 1;
	Bdisp_AreaClr(&footer, 1, getUIHeaderColor());
	Print(8, 198, "L/R VIEW UP/DN", false, getUISecondaryTextColor());
	Print(112, 198, backupView ? "F1 IMPORT" : "F2 BACKUP", false, getUIAccentColor());
	Print(205, 198, backupView ? "F3 EXPORT" : "F3 SAVE", false, getUIWarningColor());
	Print(290, 198, backupView ? "F4 DELETE" : "F4 LOAD", false, getUIAccentColor());
	
	if (statusMessage[0]) Print(20, 178, statusMessage, false, getUIWarningColor());
	DrawFrame(0);
}

void screen_savestate::handleUp() {
	statusMessage[0] = 0;
	if (backupView) {
		save_backup_catalog catalog;
		if (saveBackupCatalogLoad(emulator.settings.selectedRom, &catalog) && catalog.count) selectedBackup = (selectedBackup + catalog.count - 1) % catalog.count;
	} else {
		selectedSlot = (selectedSlot + 2) % 3;
		loadSelectedPreview();
	}
	draw();
}

void screen_savestate::handleDown() {
	statusMessage[0] = 0;
	if (backupView) {
		save_backup_catalog catalog;
		if (saveBackupCatalogLoad(emulator.settings.selectedRom, &catalog) && catalog.count) selectedBackup = (selectedBackup + 1) % catalog.count;
	} else {
		selectedSlot = (selectedSlot + 1) % 3;
		loadSelectedPreview();
	}
	draw();
}

void screen_savestate::handleLeft() { statusMessage[0] = 0; backupView = false; draw(); }
void screen_savestate::handleRight() { statusMessage[0] = 0; backupView = true; selectedBackup = 0; draw(); }

void screen_savestate::handleSelect() {
	if (backupView) {
		int index = selectedBackupEntryIndex();
		if (!hasActiveGame() || index < 0) { strcpy(statusMessage, "LOAD GAME TO RESTORE"); draw(); return; }
		if (saveBackupInspect(emulator.settings.selectedRom, index, cart[0x14E], cart[0x14F]) != SAVE_BACKUP_VALID) {
			strcpy(statusMessage, "BACKUP NOT VALID"); draw(); return;
		}
		if (emulator.restoreNamedBackup(selectedSlot, index)) strcpy(statusMessage, "BACKUP RESTORED");
		else strcpy(statusMessage, "RESTORE FAILED");
		draw(); return;
	}
	emulator.settings.saveSlot = (unsigned char)selectedSlot;
	emulator.saveSettings();
	draw();
}

void screen_savestate::handleF1() {
	if (!backupView) return;
	if (!hasActiveGame()) { strcpy(statusMessage, "LOAD A GAME TO IMPORT"); draw(); return; }
	if (saveBackupImport(emulator.settings.selectedRom, cart[0x14E], cart[0x14F])) {
		selectedBackup = 0; strcpy(statusMessage, "IMPORT COMPLETE");
	} else strcpy(statusMessage, "IMPORT FAILED: PRIZMIMP.PGS");
	draw();
}

void screen_savestate::handleF2() {
	if (backupView) {
		if (!hasActiveGame()) {
			strcpy(statusMessage, "LOAD GAME TO RENAME");
			draw();
			return;
		}
		int index = selectedBackupEntryIndex();
		if (index < 0) { strcpy(statusMessage, "NO BACKUP SELECTED"); draw(); return; }
		char newName[SAVE_CATALOG_NAME_SIZE];
		if (!promptBackupName(newName, sizeof(newName), "RENAME BACKUP")) { draw(); return; }
		if (saveBackupRename(emulator.settings.selectedRom, index, newName, cart[0x14E], cart[0x14F]))
			strcpy(statusMessage, "BACKUP RENAMED");
		else strcpy(statusMessage, "RENAME FAILED");
		draw(); return;
	}
	if (!hasActiveGame()) {
		strcpy(statusMessage, "LOAD A GAME FIRST");
		draw();
		return;
	}
	if (!emulator.hasSaveState(selectedSlot)) {
		strcpy(statusMessage, "SAVE THIS SLOT FIRST");
		draw();
		return;
	}
	save_backup_catalog catalog;
	if (!saveBackupCatalogLoad(emulator.settings.selectedRom, &catalog)) {
		strcpy(statusMessage, "CATALOGUE UNAVAILABLE");
		draw();
		return;
	}
	if (catalog.count >= SAVE_CATALOG_MAX_BACKUPS) {
		strcpy(statusMessage, "BACKUP LIMIT REACHED");
		draw();
		return;
	}
	char backupName[SAVE_CATALOG_NAME_SIZE];
	if (!promptBackupName(backupName, sizeof(backupName), "CREATE BACKUP")) {
		draw();
		return;
	}
	bool duplicateName = false;
	for (int i = 0; i < SAVE_CATALOG_MAX_BACKUPS; i++) {
		if (catalog.entries[i].used && !strcmp(catalog.entries[i].name, backupName)) {
			duplicateName = true;
			break;
		}
	}
	if (duplicateName) {
		strcpy(statusMessage, "NAME ALREADY EXISTS");
	} else if (!emulator.createNamedBackup(selectedSlot, backupName)) {
		strcpy(statusMessage, "BACKUP FAILED");
	} else {
		strcpy(statusMessage, "BACKUP CREATED");
	}
	draw();
}

void screen_savestate::handleF3() {
	if (backupView) {
		int index = selectedBackupEntryIndex();
		if (index >= 0 && saveBackupExport(emulator.settings.selectedRom, index))
			strcpy(statusMessage, "EXPORTED PRIZMEXP.PGS");
		else strcpy(statusMessage, "EXPORT FAILED");
		draw(); return;
	}
	if (!hasActiveGame()) {
		draw();
		return;
	}
	emulator.settings.saveSlot = (unsigned char)selectedSlot;
	emulator.saveSettings();
	emulator.saveState();
	loadSelectedPreview();
	draw();
}

void screen_savestate::handleF4() {
	if (backupView) {
		int index = selectedBackupEntryIndex();
		if (index < 0) { strcpy(statusMessage, "NO BACKUP SELECTED"); draw(); return; }
		if (strcmp(statusMessage, "CONFIRM DELETE WITH F4")) {
			strcpy(statusMessage, "CONFIRM DELETE WITH F4"); draw(); return;
		}
		if (saveBackupDelete(emulator.settings.selectedRom, index)) {
			strcpy(statusMessage, "BACKUP DELETED");
			if (selectedBackup >= 1) selectedBackup--;
		} else strcpy(statusMessage, "DELETE FAILED");
		draw(); return;
	}
	if (!hasActiveGame() || !emulator.hasSaveState(selectedSlot)) {
		draw();
		return;
	}
	emulator.settings.saveSlot = (unsigned char)selectedSlot;
	emulator.saveSettings();
	emulator.loadState();
	draw();
}
