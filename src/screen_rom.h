#pragma once

#include "emulator.h"

struct foundFile {
	char path[32];
};

struct screen_rom : public emulator_screen {
	foundFile* files;
	int numFiles;
	int visibleIndices[64];
	int numVisibleFiles;
	int selectedFile;
	int loadedFile;
	int curScroll;
	bool gridMode;
	bool detailsMode;
	bool hadLoadedRom;
	int activeCollection;
	char searchQuery[32];

	virtual void setup() override;
	virtual void select() override;
	virtual void deselect() override;

	// key press handles
	virtual void handleUp() override;
	virtual void handleDown() override;
	virtual void handleLeft() override;
	virtual void handleRight() override;
	virtual void handleSelect() override;
	virtual void handleF1() override;
	virtual void handleF3() override;
	virtual void handleF4() override;
	void handleSearch();
	void handleCollections();

private:
	void discoverFiles();
	void rebuildVisibleFiles();
	void sortFiles();
	void changeSort(int direction);
	void drawFiles();
	void printFitted(int x, int y, const char* value, int maxWidth, bool selected, unsigned short color);
	void drawGameDetails();
	bool matchesSearch(const char* filename) const;
	bool editText(char* value, int capacity, const char* heading);
	int findFileIndex(const char* filename) const;
	bool checkScroll();
};