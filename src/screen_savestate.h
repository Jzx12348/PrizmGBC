#pragma once

#include "emulator.h"

struct screen_savestate : public emulator_screen {
	int selectedSlot;
	int selectedBackup;
	bool backupView;
	char statusMessage[32];

	virtual void setup() override;
	virtual void select() override;
	virtual void postStateChange() override;
	virtual void handleUp() override;
	virtual void handleDown() override;
	virtual void handleLeft() override;
	virtual void handleRight() override;
	virtual void handleSelect() override;
	virtual void handleF1() override;
	virtual void handleF2() override;
	virtual void handleF3() override;
	virtual void handleF4() override;

private:
	bool hasActiveGame();
	void loadSelectedPreview();
	void draw();
	int selectedBackupEntryIndex();
	bool promptBackupName(char* name, unsigned int capacity, const char* title);
};
