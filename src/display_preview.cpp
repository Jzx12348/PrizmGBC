
// displays a frame to the a pause preview window (which is just the palette entries 0-11 at half rez) and then returns to the menu on drawFrame 

#include "debug.h"
#include "emulator.h"

#include "gpu.h"
#include "memory.h"
#include "keys.h"

#include "tilerow.inl"
#include "dmg_scanline.inl"
#include "cgb_scanline.inl"

static void renderPreviewLine() {
	if ((cpu.memory.LY_lcdline & 1) == 0) {
		if (cgb.isCGB) {
			RenderCGBScanline();

			unsigned char* previewLine = &emulator.pausePreview[80 * cpu.memory.LY_lcdline / 2];
			// every other pixel goes into the preview line, packed at 8 bpp
			for (int i = 8; i < 168; i += 2) {
				*(previewLine++) = lineBuffer[i] >> 2;
			}
		} else {
			RenderDMGScanline();

			unsigned char* previewLine = &emulator.pausePreview[80 * cpu.memory.LY_lcdline / 2];
			// every other pixel goes into the preview line, packed at 4 bpp
			for (int i = 8; i < 168; i += 2) {
				*(previewLine++) = (lineBuffer[i+1] << 2) | (lineBuffer[i] >> 2);
			}
		}

	}
}

static void renderPreviewBlankLine() {
	if ((cpu.memory.LY_lcdline & 1) == 0) {
		unsigned char* previewLine = &emulator.pausePreview[80 * cpu.memory.LY_lcdline / 2];
		memset(previewLine, 0, 80);
	}
}

static void renderPreviewScreen() {
	// Preserve the captured frame and the ROM identity so it can be stored with
	// a manual save slot after returning to the library.
	emulator.pausePreviewValid = true;
	emulator.pausePreviewCaptured = true;
	emulator.pausePreviewSlot = -1;
	emulator.pausePreviewCGB = cgb.isCGB;
	for (int i = 0; i < 64; i++) emulator.pausePreviewPalette[i] = (unsigned short)(ppuPalette[i] & 0xFFFF);
	strncpy(emulator.pausePreviewRom, emulator.settings.selectedRom, sizeof(emulator.pausePreviewRom) - 1);
	emulator.pausePreviewRom[sizeof(emulator.pausePreviewRom) - 1] = 0;
	keys.exit = true;
}

void enablePausePreview() {
	if (renderScanline != renderPreviewLine) {
		renderScanline = renderPreviewLine;
		renderBlankScanline = renderPreviewBlankLine;
		drawFramebuffer = renderPreviewScreen;
	}
}