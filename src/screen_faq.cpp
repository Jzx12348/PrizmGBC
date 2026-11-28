

#include "platform.h"
#include "screen_faq.h"
#include "calctype/fonts/consolas_intl/consolas_intl.h"

void screen_faq::setup() {
	faqHandle = -1;
	faqSize = 0;
	readOffset = 0;
	x = 0;
	textOffset = 0;
	textSize = 0;
	textBuffer = 0;
}

static unsigned char hashString(const char* str) {
	int size = strlen(str);
	unsigned int ret = 0;
	for (int i = 0; i < size; i++) {
		ret = ((ret << 5) + (ret >> 27)) ^ str[i];
	}
	return (ret & 0xFF00) >> 8;
}

void screen_faq::select() {
	ResolveBG(bg_faq);

	textOffset = 0;

	if (emulator.settings.selectedRom[0]) {
		unsigned char faqHash = hashString(emulator.settings.selectedRom);
		if (((emulator.settings.faqOffset & 0xFF000000) >> 24) == faqHash) {
			textOffset = emulator.settings.faqOffset & 0x00FFFFFF;
		}
		loadFAQ();
	}

	if (faqHandle < 0) {
		ResolveBG(bg_faq);
		Print(12, 5, "PRIZMGBC", false, getUITextColor());
		Print(12, 23, "GAME INFORMATION", false, getUIAccentColor());
		Print(18, 83, "NO GAME NOTES FOUND", false, getUITextColor());
		Print(18, 103, "Add a matching .TXT file beside", false, getUISecondaryTextColor());
		Print(18, 117, "your ROM to display game notes.", false, getUISecondaryTextColor());
		display_fill footer;
		footer.x1 = 0; footer.x2 = 383; footer.y1 = 192; footer.y2 = 215; footer.mode = 1;
		Bdisp_AreaClr(&footer, 1, getUIHeaderColor());
		Print(10, 198, "F1 LIBRARY   F2 SETTINGS", false, getUISecondaryTextColor());
		DrawFrame(0);
	}
}

void screen_faq::deselect() {
	if (textBuffer != 0) {
		free(textBuffer);
		textBuffer = 0;
	}

	if (faqHandle >= 0) {
		Bfile_CloseFile_OS(faqHandle);
		faqHandle = -1;

		// save the text offset
		textOffset += readOffset;
		unsigned char faqHash = hashString(emulator.settings.selectedRom);

		emulator.settings.faqOffset = (faqHash << 24) | (textOffset & 0x00FFFFFF);
		emulator.saveSettings();
	}
}

void screen_faq::loadFAQ() {
	char filename[64];
	unsigned short wFile[64];
	strcpy(filename, "\\\\fls0\\");
	strcat(filename, emulator.settings.selectedRom);
	char* extension = strrchr(filename, '.');
	if (!extension) return;
	strcpy(extension, ".txt");

	Bfile_StrToName_ncpy(wFile, filename, strlen(filename) + 2);
	faqHandle = Bfile_OpenFile_OS(wFile, READ, 0);
	if (faqHandle < 0) {
		return;
	}

	faqSize = Bfile_GetFileSize_OS(faqHandle);

	if (textOffset > faqSize || textOffset < 0) {
		textOffset = 0;
	}
	readOffset = 0;
	x = 0;
	readText(textOffset);
	draw();
}

void screen_faq::draw() {
	ResolveBG(bg_faq);
	display_fill top;
	top.x1 = 0; top.x2 = 383; top.y1 = 0; top.y2 = 43; top.mode = 1;
	Bdisp_AreaClr(&top, 1, getUIHeaderColor());
	display_fill accent;
	accent.x1 = 0; accent.x2 = 383; accent.y1 = 42; accent.y2 = 45; accent.mode = 1;
	Bdisp_AreaClr(&accent, 1, getUIAccentColor());
	Print(12, 5, "PRIZMGBC", false, getUITextColor());
	Print(12, 23, "GAME INFORMATION", false, getUIAccentColor());

	int curTextPos = readOffset;

	for (int y = 1; y + consolas_intl.height < 216 && curTextPos < textSize; y += consolas_intl.height) {
		const int lineSize = 384 / 5;
		char bufToDraw[lineSize + 1];
		bool skipLine = false;
		int lineStart = curTextPos;
		if (lineStart < 0 || lineStart >= textSize) break;

		if (x > 0) {
			int available = textSize - lineStart;
			int skip = min(x, available);
			for (int c = 0; c < skip; c++) {
				if (textBuffer[lineStart + c] == '\n') {
					skipLine = true;
					break;
				}
			}
		}
		if (!skipLine) {
			int start = lineStart + min(x, textSize - lineStart);
			int copyLength = min(lineSize, textSize - start);
			if (copyLength > 0) {
				memcpy(bufToDraw, textBuffer + start, copyLength);
			}
			bufToDraw[copyLength] = 0;
			for (int c = 0; c < copyLength; c++) {
				if (bufToDraw[c] == '\n') {
					bufToDraw[c] = 0;
					break;
				}
			}

			CalcType_Draw(&consolas_intl, bufToDraw, 2, y, getUITextColor(), 0, 0);
		}
		// go to next line
		do {
			curTextPos++;
		} while (curTextPos < textSize && textBuffer[curTextPos-1] != '\n');
	}

	// move down when we need to
	if (textOffset + textSize < faqSize && curTextPos >= textSize && readOffset > 2048) {
		// readText() resets readOffset, so preserve the overlap position separately.
		int nextReadOffset = readOffset - 2048;
		int nextTextOffset = textOffset + 2048;
		readText(nextTextOffset);
		readOffset = min(nextReadOffset, textSize);
		draw();
		return;
	}

	display_fill footer;
	footer.x1 = 0; footer.x2 = 383; footer.y1 = 192; footer.y2 = 215; footer.mode = 1;
	Bdisp_AreaClr(&footer, 1, getUIHeaderColor());
	Print(10, 198, "UP/DOWN SCROLL", false, getUISecondaryTextColor());
	Print(280, 198, "F1 LIBRARY", false, getUIAccentColor());
	DrawFrame(0);
}

void screen_faq::readText(int bufferPos) {
	if (faqHandle < 0 || faqSize <= 0) {
		textSize = 0;
		return;
	}

	if (bufferPos < 0) bufferPos = 0;
	if (bufferPos > faqSize) bufferPos = faqSize;
	textSize = min(4096, faqSize - bufferPos);
	textOffset = bufferPos;
	readOffset = 0;
	if (textSize <= 0) {
		textSize = 0;
		return;
	}

	// Notes are user-provided files. Allocate one extra byte and terminate
	// every read window before passing text to the renderer.
	if (textBuffer == 0) {
		textBuffer = (char*) malloc(4097);
	}
	if (textBuffer == 0) {
		textSize = 0;
		return;
	}

	Bfile_ReadFile_OS(faqHandle, textBuffer, textSize, bufferPos);
	textBuffer[textSize] = 0;
}

void screen_faq::handleDown() {
	if (faqHandle < 0) {
		return;
	}

	x = 0;

	// go to next line (twice), never advancing beyond the loaded buffer.
	for (int i = 0; i < 2; i++) {
		while (readOffset < textSize && textBuffer[readOffset++] != '\n') {}
	}

	draw();
}


void screen_faq::handleUp() {
	if (faqHandle < 0) {
		return;
	}

	x = 0;

	// If we're at the start of this window, load the preceding window first.
	if (readOffset <= 0 && textOffset > 0) {
		int newOffset = max(textOffset - 2048, 0);
		int preservedOffset = textOffset - newOffset;
		readText(newOffset);
		readOffset = min(preservedOffset, textSize);
	}

	// go to previous line (twice), keeping the offset inside the buffer.
	for (int i = 0; i < 2; i++) {
		if (readOffset > 0) {
			readOffset--;
			while (readOffset > 0 && textBuffer[readOffset - 1] != '\n') {
				readOffset--;
			}
		}
	}

	draw();
}

void screen_faq::handleRight() {
	if (faqHandle < 0) {
		return;
	}

	if (x + readOffset < textSize && textBuffer[readOffset + x] != '\n') {
		x++;
	}

	draw();
}

void screen_faq::handleLeft() {
	if (faqHandle < 0) {
		return;
	}

	if (x) {
		x--;
	}

	draw();
}