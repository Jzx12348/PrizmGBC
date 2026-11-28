
// display DMA not supported in windows simulator or emulator
#if TARGET_PRIZM

#include "platform.h"
#include "debug.h"
#include "emulator.h"

#include "memory.h"
#include "gpu.h"
#include "debug.h"
#include "main.h"

#include "display.h"

#include "snd/snd.h"
#include "keys.h"
#include "ptune2_simple/Ptune2_direct.h"

unsigned int framecounter = 0;

// Rolling FPS measurement, sampled every 30 emulated frames.
static unsigned int fpsClockTotal = 0;
static unsigned int fpsFrameTotal = 0;
static int displayedFps = 0;
static int lastOverlayFrameSkip = 999;
static int lastOverlayFps = -1;
static char performanceDisplayText[24] = { 0 };

static int frameSkip = 0;
static bool skippingFrame = false;			// whether the current frame is being skipped, determined by frameSkip value

unsigned char* lineBuffer = ((unsigned char*)0xE5017000);
unsigned char* prevLineBuffer = ((unsigned char*)0xE5017400);

// default render callbacks to 0
void(*renderScanline)(void) = 0;
void(*renderBlankScanline)(void) = 0;
void(*resolveRenderedLine)(void) = 0;
void(*drawFramebuffer)(void) = 0;

#include "tilerow.inl"
#include "dmg_scanline.inl"
#include "cgb_scanline.inl"
#include "scanline_resolve.inl"

#define LCD_GRAM	0x202
#define LCD_BASE	0xB4000000
#define SYNCO() __asm__ volatile("SYNCO\n\t":::"memory");

// DMA0 operation register
#define DMA0_DMAOR	(volatile unsigned short*)0xFE008060
#define DMA0_CHCR_0	(volatile unsigned*)0xFE00802C
#define DMA0_SAR_0	(volatile unsigned*)0xFE008020
#define DMA0_DAR_0	(volatile unsigned*)0xFE008024
#define DMA0_TCR_0	(volatile unsigned*)0xFE008028

// scanline buffer
#define scanGroup ((unsigned short*) 0xE5007000)
static int curScanBuffer = 0;

// current line within the scanline buffer
static int curScan = 0;

void DmaWaitNext(void) {
	// enable burst mode now that we are waiting
	// *DMA0_CHCR_0 |= 0x20;
	int maxIter = 200000;
	while (maxIter--) {
		if ((*DMA0_DMAOR) & 4)//Address error has occurred stop looping
			break;
		if ((*DMA0_CHCR_0) & 2)//Transfer is done
			break;

		condSoundUpdate();
	}

	SYNCO();
	*DMA0_CHCR_0 &= ~1;
	*DMA0_DMAOR = 0;
}

void DmaDrawStrip(void* srcAddress, unsigned int size) {
	// disable dma so we can issue new command
	*DMA0_CHCR_0 &= ~1;
	*DMA0_DMAOR = 0;

	*((volatile unsigned*)MSTPCR0) &= ~(1 << 21);//Clear bit 21
	*DMA0_SAR_0 = ((unsigned int)srcAddress);           //Source address is VRAM
	*DMA0_DAR_0 = LCD_BASE & 0x1FFFFFFF;				//Destination is LCD
	*DMA0_TCR_0 = size / 32;							//Transfer count bytes/32
	*DMA0_CHCR_0 = 0x00101400;
	*DMA0_DMAOR |= 1;//Enable DMA on all channels
	*DMA0_DMAOR &= ~6;//Clear flags

	*DMA0_CHCR_0 |= 1;//Enable channel0 DMA
}

inline void flushScanBuffer(int startX, int endX, int startY, int endY, int scanBufferSize) {
	TIME_SCOPE();

	DmaWaitNext();

	Bdisp_WriteDDRegister3_bit7(1);
	Bdisp_DefineDMARange(startX, endX, startY, endY);
	Bdisp_DDRegisterSelect(LCD_GRAM);

	DmaDrawStrip(&scanGroup[curScanBuffer * scanBufferSize], scanBufferSize);
	curScanBuffer = 1 - curScanBuffer;

	curScan = 0;
}

// Render into the OS framebuffer using integer nearest-neighbour scaling.
// The 1.5x mode fills the 216px display height exactly (160x144 -> 240x216).
// The 2x mode is centered and vertically cropped to the calculator display.
void resolveScanline_OS(void) {
	TIME_SCOPE();

	unsigned short* screen = (unsigned short*)GetVRAMAddress();
	const unsigned char mode = emulator.settings.scaleMode;

	if (mode == emu_scale::NONE) {
		unsigned short* dest = screen + (36 + cpu.memory.LY_lcdline) * LCD_WIDTH_PX + 112;
		for (int x = 0; x < 160; x++) {
			dest[x] = (unsigned short)GetPaletteForSrc(lineBuffer[x + 8]);
		}
		return;
	}

	if (mode == emu_scale::CROP_200) {
		const int y = cpu.memory.LY_lcdline * 2 - 36;
		if (y < 0 || y >= 216) return;
		unsigned short* out = screen + y * LCD_WIDTH_PX + 32;
		// Expand two source pixels into four destination pixels without a
		// per-pixel branch in the hot scanline loop.
		for (int x = 0; x < 160; x += 2) {
			const unsigned short color0 = (unsigned short)GetPaletteForSrc(lineBuffer[x + 8]);
			const unsigned short color1 = (unsigned short)GetPaletteForSrc(lineBuffer[x + 9]);
			out[0] = color0; out[1] = color0;
			out[2] = color1; out[3] = color1;
			out += 4;
		}
		return;
	}

	const int firstY = cpu.memory.LY_lcdline * 3 / 2;
	const int lastY = (cpu.memory.LY_lcdline + 1) * 3 / 2;
	for (int y = firstY; y < lastY && y < 216; y++) {
		unsigned short* out = screen + y * LCD_WIDTH_PX + 72;
		// 1.5x nearest-neighbour pattern: 4 source pixels become 6
		// destination pixels. This removes multiply/divide from each pixel.
		for (int x = 0; x < 160; x += 4) {
			const unsigned short color0 = (unsigned short)GetPaletteForSrc(lineBuffer[x + 8]);
			const unsigned short color1 = (unsigned short)GetPaletteForSrc(lineBuffer[x + 9]);
			const unsigned short color2 = (unsigned short)GetPaletteForSrc(lineBuffer[x + 10]);
			const unsigned short color3 = (unsigned short)GetPaletteForSrc(lineBuffer[x + 11]);
			out[0] = color0; out[1] = color0; out[2] = color1;
			out[3] = color2; out[4] = color2; out[5] = color3;
			out += 6;
		}
	}
}
void resolveScanline_NONE() {
	resolveScanline_OS();
}

static const int scaledScanline[16] = {
	0,  1,  3, 4,
	6,  7,  9, 10,
	12, 13, 15, 16,
	18, 19, 21, 22
};

void resolveScanline_LO_200(void) {
	TIME_SCOPE();

	const int bufferLines = 4;	// 960 bytes * 4 lines = 3840
	const int scanBufferSize = bufferLines * 160 * 4 * 3 / 2;
	
	curScan++;
	if (curScan == bufferLines) {
		// we've rendered as much as we can buffer, resolve to pixels and DMA it:
		unsigned char* curLineBuffer = ((unsigned char*)0xE5017000);
		unsigned int* scanline = (unsigned int*)&scanGroup[curScanBuffer*scanBufferSize];
		for (int i = 0; i < bufferLines; i += 2) {
			prevLineBuffer = curLineBuffer + curLineBuffer[0];
			lineBuffer = curLineBuffer + lineBufferSize + curLineBuffer[lineBufferSize];

			DirectTripleScanline32(scanline, scanline + 160, scanline + 320);
			scanline += 480;
			curLineBuffer += lineBufferSize * 2;

			condSoundUpdate();
		}

		// send DMA
		int startLine = (cpu.memory.LY_lcdline - bufferLines + 1) * 3 / 2;
		flushScanBuffer(38, 357, startLine, startLine + bufferLines * 3 / 2 - 1, scanBufferSize);

		// move line buffer to front
		lineBuffer = ((unsigned char*)0xE5017000);
	} else {
		// move line buffer down a line
		lineBuffer += lineBufferSize;
	}
}

void resolveScanline_HI_200(void) {
	TIME_SCOPE();

	const int bufferLines = 4;	// 960 bytes * 4 lines = 3840
	const int scanBufferSize = bufferLines * 160 * 4 * 3 / 2;
	
	curScan++;
	if (curScan == bufferLines) {
		// we've rendered as much as we can buffer, resolve to pixels and DMA it:
		unsigned char* curLineBuffer = ((unsigned char*)0xE5017000);
		unsigned int* scanline = (unsigned int*)&scanGroup[curScanBuffer*scanBufferSize];
		for (int i = 0; i < bufferLines; i += 2) {
			prevLineBuffer = curLineBuffer + curLineBuffer[0];
			lineBuffer = curLineBuffer + lineBufferSize + curLineBuffer[lineBufferSize];

			BlendTripleScanline32(scanline, scanline + 160, scanline + 320);
			scanline += 480;
			curLineBuffer += lineBufferSize * 2;

			condSoundUpdate();
		}

		// send DMA
		int startLine = (cpu.memory.LY_lcdline - bufferLines + 1) * 3 / 2;
		flushScanBuffer(38, 357, startLine, startLine + bufferLines * 3 / 2 - 1, scanBufferSize);

		// move line buffer to front
		lineBuffer = ((unsigned char*)0xE5017000);
	} else {
		// move line buffer down a line
		lineBuffer += lineBufferSize;
	}
}

void resolveScanline_LO_150(void) {
	TIME_SCOPE();

	const int bufferLines = 4;	// 720 bytes * 4 lines = 2880 bytes 
	const int scanBufferSize = bufferLines * 480 * 3 / 2;

	curScan++;
	if (curScan == bufferLines) {
		unsigned char* curLineBuffer = ((unsigned char*)0xE5017000);
		unsigned int* scanline = (unsigned int*)&scanGroup[curScanBuffer*scanBufferSize];
		for (int i = 0; i < bufferLines; i += 2) {
			prevLineBuffer = curLineBuffer + curLineBuffer[0];
			lineBuffer = curLineBuffer + lineBufferSize + curLineBuffer[lineBufferSize];

			DirectTripleScanline24(scanline, scanline + 120, scanline + 240);
			scanline += 360;
			curLineBuffer += lineBufferSize * 2;

			condSoundUpdate();
		}

		// send DMA
		int startLine = (cpu.memory.LY_lcdline - bufferLines + 1) * 3 / 2;
		flushScanBuffer(78, 317, startLine, startLine + bufferLines * 3 / 2 - 1, scanBufferSize);

		// move line buffer to front
		lineBuffer = ((unsigned char*)0xE5017000);
	} else {
		// move line buffer down a line
		lineBuffer += lineBufferSize;
	}
}

void resolveScanline_HI_150(void) {
	TIME_SCOPE();

	const int bufferLines = 4;	// 720 bytes * 4 lines = 2880 bytes
	const int scanBufferSize = bufferLines * 480 * 3 / 2;

	curScan++;
	if (curScan == bufferLines) {
		// we've rendered as much as we can buffer, resolve to pixels and DMA it:
		unsigned char* curLineBuffer = ((unsigned char*)0xE5017000);
		unsigned int* scanline = (unsigned int*)&scanGroup[curScanBuffer*scanBufferSize];
		for (int i = 0; i < bufferLines; i += 2) {
			prevLineBuffer = curLineBuffer + curLineBuffer[0] + 8;
			lineBuffer = curLineBuffer + lineBufferSize + curLineBuffer[lineBufferSize] + 8;

			BlendTripleScanline24(scanline, &prevLineBuffer[0], &lineBuffer[0], ppuPalette);
			scanline += 360;
			curLineBuffer += lineBufferSize * 2;

			condSoundUpdate();
		}

		// send DMA
		int startLine = (cpu.memory.LY_lcdline - bufferLines + 1) * 3 / 2;
		flushScanBuffer(78, 317, startLine, startLine + bufferLines * 3 / 2 - 1, scanBufferSize);

		// move line buffer to front
		lineBuffer = ((unsigned char*)0xE5017000);
	} else {
		// move line buffer down a line
		lineBuffer += lineBufferSize;
	}
}

// Keep a compact 80x72 copy of the most recently rendered game frame.
// This makes manual F3 saves produce a matching thumbnail even when the user
// saves during gameplay rather than opening the Save State Manager first.
static inline void captureSavePreviewLine() {
	if (cpu.memory.LY_lcdline & 1) return;

	unsigned char* previewLine = &emulator.pausePreview[80 * cpu.memory.LY_lcdline / 2];
	if (cgb.isCGB) {
		for (int i = 8; i < 168; i += 2) *(previewLine++) = lineBuffer[i] >> 2;
	} else {
		for (int i = 8; i < 168; i += 2) {
			*(previewLine++) = (lineBuffer[i + 1] << 2) | (lineBuffer[i] >> 2);
		}
	}
}

void scanlineDMG(void) {
	if (skippingFrame)
		return;

	TIME_SCOPE();

	RenderDMGScanline();
	captureSavePreviewLine();
	resolveRenderedLine();
}

void scanlineCGB() {
	if (skippingFrame)
		return;

	TIME_SCOPE();

	RenderCGBScanline();

	if (cgb.dirtyPalette) {
		cgbResolvePalette();
	}

	captureSavePreviewLine();
	resolveRenderedLine();
}

void scanlineBlank(void) {
	skippingFrame = false;

	TIME_SCOPE();

	memset(lineBuffer, 0, 167);
	resolveRenderedLine();
}

void drawFramebufferMain(void) {
	TIME_SCOPE();

	// frame counter
	framecounter++;

	// use TMU1 to establish time between frames
	static unsigned int counterStart = 0x7FFFFFFF;		// max int
	unsigned int counterRegs = 0x0004;
	unsigned int tmu1Clocks = 0;
	if (REG_TMU_TCR_1 != counterRegs || (REG_TMU_TSTR & 2) == 0) {
		// tmu1 needs to be set up
		REG_TMU_TSTR &= ~(1 << 1);

		REG_TMU_TCOR_1 = counterStart;   // max int
		REG_TMU_TCNT_1 = counterStart;
		REG_TMU_TCR_1 = counterRegs;    // max division, no interrupt needed

		// enable TMU1
		REG_TMU_TSTR |= (1 << 1);

		tmu1Clocks = 0;
	} else {
		// expected TMU1 based sim frame time (for 59.7 FPS)
		unsigned int simFrameTime = Ptune2_GetPLLFreq() * 241 >> Ptune2_GetPFCDiv();
		tmu1Clocks = counterStart - REG_TMU_TCNT_1;

		// auto frameskip adjustment based on pre clamped time
		static unsigned int collectedTime = 0;
		static unsigned int collectedFrames = 0;
		collectedTime += tmu1Clocks;
		collectedFrames++;
		if (frameSkip < 0 && collectedFrames > 12) {
			int speedUpTime = simFrameTime * 95 / 100;
			int slowDownTime = simFrameTime * 105 / 100;
			int avgTime = collectedTime / collectedFrames;
			collectedTime = 0;
			collectedFrames = 0;

			if (avgTime < speedUpTime && frameSkip != -1) {
				frameSkip++;
			} else if (avgTime > slowDownTime && frameSkip != -25) {
				frameSkip--;
			}
		}

		// clamp speed by waiting for frame time
		if (emulator.settings.clampSpeed) {
			int rtcBackup = RTC_GetTicks();
			int maxIter = 1000;
			while (tmu1Clocks < simFrameTime && RTC_GetTicks() - rtcBackup < 3 && maxIter--) {
				condSoundUpdate();
				// sleep .1 milliseconds at a time til we are ready for the frame
				CMT_Delay_micros(100);
				tmu1Clocks = counterStart - REG_TMU_TCNT_1;
			}
		}

		counterStart = REG_TMU_TCNT_1;
	}

	// determine frame rate based on last framebuffer call:
#if DEBUG
	static unsigned int totalClocks = 0;
	totalClocks += tmu1Clocks;
	if (framecounter % 256 == 0) {
		static int fps = 0;
		int curfps = ((143994 * 256 * Ptune2_GetPLLFreq()) >> Ptune2_GetPFCDiv()) / totalClocks;

		if (curfps != fps) {
			fps = curfps;
			// report frame rate:
			memset(ScopeTimer::debugString, 0, sizeof(ScopeTimer::debugString));
			sprintf(ScopeTimer::debugString, "FPS:%d.%d, Skip:%d", fps / 10, fps % 10, frameSkip);
		}

		totalClocks = 0;
	}
#endif

	// Measure FPS only when a performance display is requested.
	// Sampling every 30 frames avoids per-frame clock-frequency calculations.
	if (emulator.settings.performanceDisplayMode && tmu1Clocks) {
		fpsClockTotal += tmu1Clocks;
		fpsFrameTotal++;
		if (fpsFrameTotal >= 30) {
			int fpsTenths = ((143994 * fpsFrameTotal * Ptune2_GetPLLFreq()) >> Ptune2_GetPFCDiv()) / fpsClockTotal;
			displayedFps = fpsTenths / 10;
			fpsClockTotal = 0;
			fpsFrameTotal = 0;
		}
	} else if (!emulator.settings.performanceDisplayMode) {
		fpsClockTotal = 0;
		fpsFrameTotal = 0;
	}

	// determine frame skip
	skippingFrame = false;
	if (frameSkip && framecounter > 4) {
		if (frameSkip < 0) {
			// reverse the bits of the previous frame counter xor'd with this one and
			// compare against our ratio:
			int f = (framecounter % 32) ^ ((framecounter + 1) % 32);
			f = ((f & 0x10) >> 4) | ((f & 0x8) >> 2) | ((f & 0x2) << 2) | ((f & 0x01) << 4);

			// negative is automatic (frame skip amt stored in HOW negative it is)
			skippingFrame = f < -frameSkip;
		} else {
			skippingFrame = (framecounter % (frameSkip + 1)) != 0;
		}
	}

	if (emulator.settings.sound) sndUpdate();

	if (skippingFrame) {
		refreshKeys(false);
		return;
	}

	// Optional performance display. The compact FPS string is rebuilt only
	// when its sampled value or frame-skip mode changes; drawing is required
	// on each presented frame because the game framebuffer is refreshed.
	unsigned char displayMode = emulator.settings.performanceDisplayMode;
	if (displayMode) {
		int overlayFrameSkip = (displayMode == 2) ? frameSkip : 999;
		if (displayedFps != lastOverlayFps || overlayFrameSkip != lastOverlayFrameSkip) {
			if (displayMode == 1) {
				sprintf(performanceDisplayText, "%d FPS", displayedFps);
			} else if (frameSkip < 0) {
				sprintf(performanceDisplayText, "%d FPS  FS:AUTO", displayedFps);
			} else {
				sprintf(performanceDisplayText, "%d FPS  FS:%d", displayedFps, frameSkip);
			}
			lastOverlayFps = displayedFps;
			lastOverlayFrameSkip = overlayFrameSkip;
		}
		int fpsX = 2;
		int fpsY = 2;
		PrintMini(&fpsX, &fpsY, performanceDisplayText, 0, 0xffffffff, 0, 0, COLOR_LIGHTGREEN, COLOR_BLACK, 1, 0);
	}

	// The scanline callbacks have now rendered a complete frame. Snapshot the
	// palette and ROM identity so an in-game F3 save can persist a matching
	// preview without requiring a MENU exit first.
	emulator.pausePreviewValid = true;
	emulator.pausePreviewCaptured = true;
	emulator.pausePreviewCGB = cgb.isCGB;
	emulator.pausePreviewSlot = -1;
	for (int i = 0; i < 64; i++) emulator.pausePreviewPalette[i] = (unsigned short)(ppuPalette[i] & 0xFFFF);
	strncpy(emulator.pausePreviewRom, emulator.settings.selectedRom, sizeof(emulator.pausePreviewRom) - 1);
	emulator.pausePreviewRom[sizeof(emulator.pausePreviewRom) - 1] = 0;

	// Present through the calculator OS instead of writing directly to the
	// legacy LCD GRAM port. This supports the 2025 fx-CG50 display revision.
	Bdisp_PutDisp_DD();

	// good time to refresh keys and check for os requests and such
	refreshKeys(true);
}

void SetupDisplayDriver(char withFrameskip) {
	// Reset per-game rendering state. Game pixels are presented through the
	// OS framebuffer, so no legacy LCD DMA state is required here.
	curScanBuffer = 0;
	curScan = 0;
	skippingFrame = false;
	framecounter = 0;
	lineBuffer = ((unsigned char*)0xE5017000);
	prevLineBuffer = ((unsigned char*)0xE5017400);

	frameSkip = withFrameskip;

	// Reset PPU frame state as well as the LCD DMA buffers. cpuReset() can be
	// called for a new ROM while these globals survive from the previous game.
	// A stale invalidFrame flag suppresses both scanline rendering and frame DMA,
	// which presents as a permanently black game screen while input still works.
	invalidFrame = false;
	windowLineOffset = 0;

	drawFramebuffer = drawFramebufferMain;

	renderScanline = cgb.isCGB ? scanlineCGB : scanlineDMG;
	renderBlankScanline = scanlineBlank;

	lineBuffer = ((unsigned char*)0xE5017000);
	prevLineBuffer = ((unsigned char*)0xE5017400);

	// Use the OS-managed framebuffer presenter on every setting. The legacy
	// scaled presenters all write directly to the old LCD controller.
	resolveRenderedLine = resolveScanline_OS;
}

#endif