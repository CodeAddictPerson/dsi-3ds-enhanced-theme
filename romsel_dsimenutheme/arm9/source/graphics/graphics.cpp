/*-----------------------------------------------------------------
 Copyright (C) 2015
	Matthew Scholefield

 This program is free software; you can redistribute it and/or
 modify it under the terms of the GNU General Public License
 as published by the Free Software Foundation; either version 2
 of the License, or (at your option) any later version.

 This program is distributed in the hope that it will be useful,
 but WITHOUT ANY WARRANTY; without even the implied warranty of
 MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 GNU General Public License for more details.

 You should have received a copy of the GNU General Public License
 along with this program; if not, write to the Free Software
 Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA  02110-1301, USA.

------------------------------------------------------------------*/

#include "graphics.h"
#include <ctime>
#include <cmath>
#include <dirent.h>
#include <maxmod9.h>
#include <nds/arm9/dldi.h>

#include "../errorScreen.h"
#include "../iconTitle.h"
#include "../language.h"
#include "../ndsheaderbanner.h"
#include "common/twlmenusettings.h"
#include "common/flashcard.h"
#include <gl2d.h>
#include "common/lzss.h"
#include "common/tonccpy.h"
#include "common/systemdetails.h"
#include "common/my_rumble.h"
#include "common/logging.h"
#include "myDSiMode.h"
#include "date.h"
#include "iconHandler.h"
#include "fileBrowse.h"
#include "fontHandler.h"
#include "graphics/ThemeTextures.h"
#include "common/lodepng.h"
#include "launchDots.h"
#include "queueControl.h"
#include "sound.h"
#include "startborderpal.h"
//#include "ndma.h"
#include "color.h"
#include "ThemeConfig.h"
#include "themefilenames.h"
#include "common/ColorLut.h"
#include "tool/colortool.h"

#include "bubbles.h"	// For HBL theme

#define CONSOLE_SCREEN_WIDTH 32
#define CONSOLE_SCREEN_HEIGHT 24

#define colorsToCache (208*16)

static glImage hblBubbles[32 * 64];
static int hblBubblesID = 0;

static int backBubblesYpos_def[4] = {256, 256+56, 256+32, 256+16};
static int frontBubblesYpos_def[3] = {256, 256+64, 256+32};

static int backBubblesYpos[4] = {256, 256+56, 256+32, 256+16};
static int frontBubblesYpos[3] = {256, 256+64, 256+32};

static float initialDropSpeed = 7.0f;

extern bool whiteScreen;
extern bool fadeType;
extern bool fadeSpeed;
extern bool fadeSleep;
extern bool controlTopBright;
extern bool controlBottomBright;
int fadeDelay = 0;


extern int colorRvalue;
extern int colorGvalue;
extern int colorBvalue;

extern bool dropDown;
int dropDelay[5];
int dropBounce[5];
float dropDownY[5] = { 0.0f };
float dropSpeed[5] = { 0.0f };
int titleboxYposDropDown[5];

extern int currentBg;
extern bool showSTARTborder;
extern bool needToPlayStopSound;
extern int waitForNeedToPlayStopSound;
extern int movingApp;
extern int movingAppXpos;
extern int movingAppYpos;
extern bool movingAppIsDir;
extern bool draggingIcons;
float movingArrowYpos = 59;
bool movingArrowYdirection = true;
bool showMovingArrow = false;
bool displayGameIcons = false;
bool rumblePos = false;

extern bool buttonArrowTouched[2];
extern bool scrollWindowTouched;
extern bool useRumble;

extern bool applaunchprep;

int screenBrightness = 31;
static bool secondBuffer = false;

static int colonTimer = 0;
extern bool showColon;
//static int loadingSoundTimer = 30;

int movetimer = 0;

int titleboxYmovepos = 0;

extern int spawnedtitleboxes;
extern int file_count;
extern int last_used_box;
extern bool backFound;

int grid3DSRows = 3; // 1..4 (default 3 = authentic 5x3)
bool zoomAnimActive = false;
bool zoomModeSwapping = false;
int zoomAnimFrame = 0;
Grid3DSLayout zoomAnimFromL = { 3, 5, 44, 44, 20, 31, 40, 32, 4 };
int zoomAnimFromScrollCol = 0;
int zoomAnimFromScrollPx = 0;
static constexpr int ZOOM_ANIM_FRAMES = 10;
static const u16 kZoomEase[ZOOM_ANIM_FRAMES + 1] = {
	0, 50, 96, 138, 174, 204, 226, 242, 251, 255, 256
};
int grid3DSScrollCol[2] = {0, 0};
int grid3DSScrollPx[2] = {0, 0};
volatile int pendingScrollCol3DS = -1;
volatile int swapOverrideSide3DS = 0;
volatile int swapGpuFence3DS = 0;
volatile int swapEaseTargetCol3DS = -1;
volatile int swapActiveDir3DS = 0;
bool grid3DSScrollDrag = false;
static int cursor3DSDrawX = GRID3DS_ORIGIN_X;
static int cursor3DSDrawY = GRID3DS_ORIGIN_Y;

static const Grid3DSLayout kGrid3DSLayouts[4] = {
	// rows, cols, pitchX, pitchY, originX, originY, tileSize, iconSize, iconOff
	{ 1, 3, 76, 76, 16, 58, 72, 64, 4 }, // 3x1 max zoom-in  (exact 2x 64x64 icons)
	{ 2, 4, 56, 58, 19, 40, 50, 40, 5 }, // 4x2 large
	{ 3, 5, 44, 44, 20, 31, 40, 32, 4 }, // 5x3 default      (exact 1x 32x32 icons)
	{ 4, 7, 32, 32, 18, 32, 28, 22, 3 }, // 7x4 compact      (40-bank direct)
};

const Grid3DSLayout &grid3DSLayout() {
	const int idx = std::clamp(grid3DSRows, 1, 4) - 1;
	return kGrid3DSLayouts[idx];
}
bool cursor3DSSnap = true;
int pressed3DSUI = 0;
int pressed3DSUITimer = 0;
bool folderOpenAnimActive = false;
int folderOpenAnimFrame = 0;
int folderOpenAnimX = 0;
int folderOpenAnimY = 0;
bool homeSettingsSheetActive = false;
bool homeSettingsSheetRedraw = false;
int homeSettingsFocus = 0;
int homeSettingsBrightness = 5;
bool homeSettingsSfxEnabled = true;
bool selectMenu3DSActive = false;
int selectMenu3DSFocus = 0;
int selectMenu3DSCount = 4;
int selectMenu3DSOps[4] = {0, 1, 2, 4};
bool selectMenu3DSDisabled[4] = {false, false, false, false};
bool perGame3DSActive = false;
int perGame3DSTotal = 0;
int perGame3DSFirst = 0;
int perGame3DSFocus = 0;
int perGame3DSVisible = 0;
bool perGame3DSIsAction[3] = {false, false, false};

int grid3DSMaxScrollCol(int lastUsedBox) {
	if (lastUsedBox < 0)
		return 0;
	const Grid3DSLayout &L = grid3DSLayout();
	const int totalCols = (lastUsedBox / L.rows) + 1;
	return std::max(0, totalCols - L.cols);
}

void grid3DSEnsureVisible(int curPos, int lastUsedBox) {
	const int dev = ms().secondaryDevice;
	const Grid3DSLayout &L = grid3DSLayout();
	const int maxScroll = grid3DSMaxScrollCol(lastUsedBox);
	const int curCol = std::max(0, curPos) / L.rows;
	if (curCol < grid3DSScrollCol[dev])
		grid3DSScrollCol[dev] = curCol;
	else if (curCol >= grid3DSScrollCol[dev] + L.cols)
		grid3DSScrollCol[dev] = curCol - (L.cols - 1);
	grid3DSScrollCol[dev] = std::clamp(grid3DSScrollCol[dev], 0, maxScroll);
}

std::vector<std::string> photoList;
static std::string photoPath;
uint photoWidth, photoHeight;
int titleboxXmovespeed[8] = {12, 10, 8, 8, 8, 8, 6, 4};
#define titleboxXscrollspeed 8
int titleboxXpos[2] = {0};
int titleboxXdest[2] = {0};
int titleboxYpos = 85; // 85, when dropped down
int iconYposOnTitleBox = 12;
int titlewindowXpos[2] = {0};
int titlewindowXdest[2] = {0};
int titleboxXspeed = 3; // higher is SLOWER
int titleboxXspacing = 58;

bool reloadDate = false;
bool reloadTime = false;
bool showLshoulder = false;
bool showRshoulder = false;

bool showProgressIcon = false;
bool showProgressBar = false;
int progressBarLength = 0;
extern bool useTwlCfg;

int progressAnimNum = 0;
int progressAnimDelay = 0;

bool startBorderZoomOut = false;
int startBorderZoomAnimSeq[5] = {0, 1, 2, 1, 0};
int startBorderZoomAnimNum = 0;
int startBorderZoomAnimDelay = 0;


// int launchDotFrame[12];
// int launchDotCurrentChangingFrame = 0;
// bool launchDotDoFrameChange = false;

bool showdialogbox = false;
bool dboxInFrame = false;
bool dboxStopped = true;
bool dbox_showIcon = false;
bool dbox_selectMenu = false;
float dbox_movespeed = 22;
float dbox_Ypos = -192;
int bottomScreenBrightness = 255;

int bottomBgState = 0; // 0 = Uninitialized, 1 = No Bubble, 2 = bubble, 3 = moving.
int prevBottomBgState = 1;

int vblankRefreshCounter = 0;

u32 rotatingCubesLoaded = false;	// u32 used instead of bool, to fix a weird bug

bool rocketVideo_playVideo = false;
bool rocketVideo_topVisible = true;	// False while box art covers the top band
int rocketVideo_videoYpos = 78;
int rocketVideo_videoYposBottom = 78;
int frameOf60fps = 60;
int rocketVideo_videoFrames = 249;	// Last frame number in the file
int rocketVideo_loopFrame = 0;		// Frame the video goes back to after the last one
int rocketVideo_currentFrame = 0;	// Next frame to blit
int rocketVideo_prevFrame = -1;		// Last frame blitted, or -1
bool rocketVideo_field = false;		// Field of rocketVideo_currentFrame when interlaced
u8 rocketVideo_fps = 25;
u8 rocketVideo_height = 56;		// Stored rows per frame; the field height when interlaced
u8 rocketVideo_bandHeight = 56;		// Rows the video occupies on screen
bool rocketVideo_interlaced = false;
bool rocketVideo_dualScreen = false;	// Two sub-frames per frame, top then bottom
bool rocketVideo_onTop = true;		// A band plays on the top screen
bool rocketVideo_onBottom = false;	// A band plays on the bottom screen
bool rocketVideo_indexed = false;	// 8 BPP: frames hold palette indices followed by their palette
bool rocketVideo_hasAlpha = false;	// Pixels with bit 15 clear show the theme behind them
u32 *rocketVideo_spanIndex = NULL;	// Per sub-frame offsets into rocketVideo_spanData
u16 *rocketVideo_spanData = NULL;	// Alpha run lists, see AlphaSpanWriter
bool rocketVideo_weaveRefill = false;	// Repaint both fields on the next frame
// Top screen GUI pixels inside the band, kept in front of the video: per screen row, the
// number of [start, end) pairs in rocketVideo_guiRuns. Built by ThemeTextures::flushTopGui().
u8 rocketVideo_guiRunCount[SCREEN_HEIGHT] = {0};
u16 rocketVideo_guiRuns[SCREEN_HEIGHT][2 * ROCKET_VIDEO_GUI_RUNS] = {{0}};
int rocketVideo_guiRows = 0;		// Rows with a non-zero rocketVideo_guiRunCount
int rocketVideo_frameDelay = 0;
bool rocketVideo_frameDelayEven = true; // For 24FPS
bool rocketVideo_loadFrame = true;
u16* colorTable = NULL;

int bubbleYpos = 80;
int bubbleXpos = 122;

void vramcpy_ui(void *dest, const void *src, int size) {
	u16 *destination = (u16 *)dest;
	u16 *source = (u16 *)src;
	while (size > 0) {
		*destination++ = *source++;
		size -= 2;
	}
}

extern mm_sound_effect snd_stop;
//extern mm_sound_effect snd_loading;
extern mm_sound_effect mus_menu;

void ClearBrightness(void) {
	fadeType = true;
	screenBrightness = 0;
	swiWaitForVBlank();
}

bool screenFadedIn(void) { return (screenBrightness == 0); }
bool screenFadedOut(void) { return (screenBrightness > 24); }

bool invertedColors = false;
bool noWhiteFade = false;

// Ported from PAlib (obsolete)
void SetBrightness(u8 screen, s8 bright) {
	if ((invertedColors && bright != 0) || (noWhiteFade && bright > 0)) {
		bright -= bright*2; // Invert brightness to match the inverted colors
	}

	u16 mode = 1 << 14;

	if (bright < 0) {
		mode = 2 << 14;
		bright = -bright;
	}
	if (bright > 31)
		bright = 31;
	*(vu16*)(0x0400006C + (0x1000 * screen)) = bright + mode;
}

//-------------------------------------------------------
// set up a 2D layer construced of bitmap sprites
// this holds the image when rendering to the top screen
//-------------------------------------------------------

// void initSubSprites(void) {

// 	oamInit(&oamSub, SpriteMapping_Bmp_2D_256, false);
// 	int id = 0;

// 	// set up a 4x3 grid of 64x64 sprites to cover the screen
// 	for (int y = 0; y < 3; y++)
// 		for (int x = 0; x < 4; x++) {
// 			oamSub.oamMemory[id].attribute[0] = ATTR0_BMP | ATTR0_SQUARE | (64 * y);
// 			oamSub.oamMemory[id].attribute[1] = ATTR1_SIZE_64 | (64 * x);
// 			oamSub.oamMemory[id].attribute[2] = ATTR2_ALPHA(1) | (8 * 32 * y) | (8 * x);
// 			++id;
// 		}

// 	swiWaitForVBlank();

// 	oamUpdate(&oamSub);
// }

void bottomBgLoad(int drawBubble, bool init = false) {
	const int bottomBgStateBefore = bottomBgState;
	if (init || drawBubble == 0 || (drawBubble == 2 && ms().is3DSTheme())) {
		if (bottomBgState != 1) {
			tex().drawBottomBg(1);
			bottomBgState = 1;
		}
	} else if (drawBubble == 1) {
		if (bottomBgState != 2) {
			tex().drawBottomBg(2);
			bottomBgState = 2;
		}
	} else if (drawBubble == 2 && ms().theme == TWLSettings::EThemeDSi) {
		if (bottomBgState != 3) {
			tex().drawBottomBg(3);
			bottomBgState = 3;
		}
	}
	// drawBottomBg() commits around the second video band, whose transparent pixels still
	// show the old background until the band is fully repainted.
	if (rotatingCubesLoaded && rocketVideo_onBottom && bottomBgState != bottomBgStateBefore) {
		const int oldIE = enterCriticalSection();
		rocketVideo_loadFrame = true;	// Repaint the band without waiting for the next frame
		rocketVideo_weaveRefill = true;
		leaveCriticalSection(oldIE);
	}

	if (ms().macroMode && prevBottomBgState != bottomBgState) {
		reloadDate = true;
		reloadTime = true;
		tex().resetCachedVolumeLevel();
		tex().resetCachedBatteryLevel();
		tex().resetProfileName();
		drawCurrentDate();
		drawCurrentTime();
		tex().drawVolumeImageCached();
		tex().drawBatteryImageCached();
		tex().drawProfileName();
		prevBottomBgState = bottomBgState;
	}
}

void bottomBgRefresh() { bottomBgLoad(currentBg, false); }

void drawBubble(const glImage *images) { glSprite(bubbleXpos, bubbleYpos, GL_FLIP_NONE, &images[0]); }

void drawDbox() {
	for (int y = 0; y < 192 / 16; y++) {
		for (int x = 0; x < 256 / 16; x++) {
			int i = y * 16 + x;
			glSprite(x * 16, dbox_Ypos + y * 16, GL_FLIP_NONE, &tex().dialogboxImage()[i & 255]);
		}
	}
}

void reloadDboxPalette() { tex().reloadPalDialogBox(); }

u8 *rotatingCubesLocation = (u8*)NULL;

void frameRateHandler(void) {
	frameOf60fps++;
	if (frameOf60fps > 60) frameOf60fps = 1;

	if (!rocketVideo_playVideo)
		return;
	if (!rocketVideo_loadFrame) {
		rocketVideo_frameDelay++;
		switch (rocketVideo_fps) {
			case 11:
				rocketVideo_loadFrame = (rocketVideo_frameDelay == 5+rocketVideo_frameDelayEven);
				break;
			case 24:
				rocketVideo_loadFrame = (rocketVideo_frameDelay == 2+rocketVideo_frameDelayEven);
				break;
			case 25:
				rocketVideo_loadFrame = (frameOf60fps == 1
									  || frameOf60fps == 3
									  || frameOf60fps == 5
									  || frameOf60fps == 7
									  || frameOf60fps == 9
									  || frameOf60fps == 11
									  || frameOf60fps == 14
									  || frameOf60fps == 16
									  || frameOf60fps == 19
									  || frameOf60fps == 21
									  || frameOf60fps == 24
									  || frameOf60fps == 26
									  || frameOf60fps == 29
									  || frameOf60fps == 31
									  || frameOf60fps == 34
									  || frameOf60fps == 36
									  || frameOf60fps == 39
									  || frameOf60fps == 41
									  || frameOf60fps == 44
									  || frameOf60fps == 46
									  || frameOf60fps == 49
									  || frameOf60fps == 51
									  || frameOf60fps == 54
									  || frameOf60fps == 56
									  || frameOf60fps == 59);
				break;
			case 48:
				rocketVideo_loadFrame = (frameOf60fps != 3
							&& frameOf60fps != 8
							&& frameOf60fps != 13
							&& frameOf60fps != 18
							&& frameOf60fps != 23
							&& frameOf60fps != 28
							&& frameOf60fps != 33
							&& frameOf60fps != 38
							&& frameOf60fps != 43
							&& frameOf60fps != 48
							&& frameOf60fps != 53
							&& frameOf60fps != 58);
				break;
			case 50:
				rocketVideo_loadFrame = (frameOf60fps != 3
							&& frameOf60fps != 9
							&& frameOf60fps != 16
							&& frameOf60fps != 22
							&& frameOf60fps != 28
							&& frameOf60fps != 34
							&& frameOf60fps != 40
							&& frameOf60fps != 46
							&& frameOf60fps != 51
							&& frameOf60fps != 58);
				break;
			default:
				rocketVideo_loadFrame = (rocketVideo_frameDelay == 60/rocketVideo_fps);
				break;
		}
	}
}

// Last frame blitted to each screen's even and odd rows, or -1 when unknown. Only
// transparent pixels that were opaque in that frame need the background put back:
// everywhere else the background is already on screen.
// Screen 0 is the top band and 1 the bottom band.
static int alphaLastFrame[2][2] = {{-1, -1}, {-1, -1}};

// Band lines of each screen's fields whose background changed since they were last blitted,
// as [start, end). They restore every transparent pixel, not only those the previous frame
// covered.
static int alphaDirtyStart[2][2] = {{0, 0}, {0, 0}};
static int alphaDirtyEnd[2][2] = {{0, 0}, {0, 0}};

void resetVideoAlphaTracking(void) {
	for (int screen = 0; screen < 2; screen++) {
		alphaLastFrame[screen][0] = -1;
		alphaLastFrame[screen][1] = -1;
	}
}

// The background under screen rows [y0, y1) of a band changed.
void invalidateVideoAlphaRows(int screen, int y0, int y1) {
	const int bandY = screen ? rocketVideo_videoYposBottom : rocketVideo_videoYpos;
	int r0 = y0 - bandY;
	int r1 = y1 - bandY;
	if (r0 < 0) r0 = 0;
	if (r1 > rocketVideo_bandHeight) r1 = rocketVideo_bandHeight;
	if (r0 >= r1) return;

	const int oldIE = enterCriticalSection();
	for (int parity = 0; parity < 2; parity++) {
		int start = r0, end = r1;
		if (rocketVideo_interlaced) {
			// Field line l covers band row 2l + parity
			start = (r0 - parity + 1) / 2;
			end = (r1 - parity + 1) / 2;
		} else if (parity) {
			break;
		}
		if (start >= end) continue;
		if (alphaDirtyStart[screen][parity] >= alphaDirtyEnd[screen][parity]) {
			alphaDirtyStart[screen][parity] = start;
			alphaDirtyEnd[screen][parity] = end;
		} else {
			if (start < alphaDirtyStart[screen][parity]) alphaDirtyStart[screen][parity] = start;
			if (end > alphaDirtyEnd[screen][parity]) alphaDirtyEnd[screen][parity] = end;
		}
	}
	leaveCriticalSection(oldIE);
}

static inline void copyVideoRun(u16 *dst, const u16 *src, int x, int end) {
	tonccpy(dst + x, src + x, sizeof(u16) * (end - x));
}

// Write one field of an interlaced video into every other row of the band, leaving the
// rows of the opposite field in place. The theme's whole UI shares the bitmap layer, so
// the affine stretch a dedicated player would use is not available here.
// Blocking transfers: the channel is free again by the time this returns, which keeps the
// dmaBusy() waits elsewhere correct.
ITCM_CODE static void weaveVideoField(u8 channel, const u8 *src, u16 *bandTop, int parity) {
	u16 *dst = bandTop + (parity ? SCREEN_WIDTH : 0);
	for (u8 line = 0; line < rocketVideo_height; line++) {
		dmaCopyWords(channel, src, dst, 0x200);
		src += 0x200;
		dst += SCREEN_WIDTH * 2;
	}
}

// Span row header for a row whose run list did not fit: blit it pixel by pixel.
#define ALPHA_ROW_PER_PIXEL 0xFFFF

static inline const u16 *nextAlphaRow(const u16 *row) {
	return row + 1 + ((*row == ALPHA_ROW_PER_PIXEL) ? 0 : *row);
}

// Write one row from its run list: opaque runs from the video, transparent runs from the
// background where the previous frame's row (if known) had opaque pixels.
ITCM_CODE static void blitAlphaRow(const u16 *src, u16 *dst, const u16 *bg, const u16 *cur, const u16 *prev) {
	if (*cur == ALPHA_ROW_PER_PIXEL) {
		for (int x = 0; x < SCREEN_WIDTH; x++) {
			dst[x] = (src[x] & BIT(15)) ? src[x] : bg[x];
		}
		return;
	}
	if (prev && *prev == ALPHA_ROW_PER_PIXEL) {
		prev = NULL; // Its runs are unknown, so restore every transparent pixel
	}

	int curFlips = *cur++;
	int prevFlips = 0;
	if (prev) prevFlips = *prev++;
	bool prevOpaque = true;

	int x = 0;
	bool opaque = true;
	while (x < SCREEN_WIDTH) {
		const int end = curFlips ? *cur : SCREEN_WIDTH;
		if (curFlips) {
			cur++;
			curFlips--;
		}
		if (end > x) {
			if (opaque) {
				copyVideoRun(dst, src, x, end);
			} else if (!prev) {
				copyVideoRun(dst, bg, x, end);
			} else {
				for (int a = x; a < end;) {
					int prevEnd = prevFlips ? *prev : SCREEN_WIDTH;
					while (prevEnd <= a) {
						prev++;
						prevFlips--;
						prevOpaque = !prevOpaque;
						prevEnd = prevFlips ? *prev : SCREEN_WIDTH;
					}
					const int b = (prevEnd < end) ? prevEnd : end;
					if (prevOpaque) copyVideoRun(dst, bg, a, b);
					a = b;
				}
			}
		}
		x = end;
		opaque = !opaque;
	}
}

// screen picks the band's tracking, subFrame which of the frame's stored pictures to show.
ITCM_CODE static void blitAlphaBand(int screen, u32 subFrame, const u16 *src, u16 *dst, const u16 *bg, int frame, int parity) {
	const u32 screens = rocketVideo_dualScreen ? 2 : 1;
	const u16 *cur = rocketVideo_spanData + rocketVideo_spanIndex[(u32)frame * screens + subFrame];
	const int prevFrame = alphaLastFrame[screen][parity];
	const u16 *prev = (prevFrame < 0) ? NULL
		: rocketVideo_spanData + rocketVideo_spanIndex[(u32)prevFrame * screens + subFrame];
	const int dirtyStart = alphaDirtyStart[screen][parity];
	const int dirtyEnd = alphaDirtyEnd[screen][parity];

	const int rowStep = SCREEN_WIDTH * (rocketVideo_interlaced ? 2 : 1);
	if (parity) {
		dst += SCREEN_WIDTH;
		bg += SCREEN_WIDTH;
	}
	for (int line = 0; line < rocketVideo_height; line++) {
		const u16 *curNext = nextAlphaRow(cur);
		const u16 *prevNext = prev ? nextAlphaRow(prev) : NULL;
		const bool dirty = (line >= dirtyStart && line < dirtyEnd);
		blitAlphaRow(src, dst, bg, cur, dirty ? NULL : prev);
		cur = curNext;
		prev = prevNext;
		src += SCREEN_WIDTH;
		dst += rowStep;
		bg += rowStep;
	}
	alphaLastFrame[screen][parity] = frame;
	alphaDirtyStart[screen][parity] = 0;
	alphaDirtyEnd[screen][parity] = 0;
}

// The top screen's GUI is drawn into the same bitmap as the video, so copy its pixels back
// over the band to keep it in front.
ITCM_CODE static void overlayTopGui(u16 *band, const u16 *gui) {
	for (int line = 0; line < rocketVideo_bandHeight; line++) {
		const u16 *run = rocketVideo_guiRuns[rocketVideo_videoYpos + line];
		for (int i = rocketVideo_guiRunCount[rocketVideo_videoYpos + line]; i > 0; i--, run += 2) {
			copyVideoRun(band, gui, run[0], run[1]);
		}
		band += SCREEN_WIDTH;
		gui += SCREEN_WIDTH;
	}
}

// 8 BPP videos keep each sub-frame as palette indices followed by its palette, and only turn
// into 16 BPP here: half the memory of storing them expanded, for a lookup per pixel.
ITCM_CODE static void expandIndexedBand(u16 *band, const u8 *frame, int parity) {
	const u16 *const palette = (const u16*)(frame + (0x100 * rocketVideo_height));
	const int rowStep = SCREEN_WIDTH * (rocketVideo_interlaced ? 2 : 1);
	u16 *row = band + (parity ? SCREEN_WIDTH : 0);
	const u8 *index = frame;
	for (int line = 0; line < rocketVideo_height; line++) {
		for (int x = 0; x < SCREEN_WIDTH; x++) {
			row[x] = palette[index[x]];
		}
		index += SCREEN_WIDTH;
		row += rowStep;
	}
}

static void blitVideoFrame(int frame, int parity) {
	const u32 frameBytes = rocketVideo_indexed ? (0x100 * rocketVideo_height) + 0x200 : 0x200 * rocketVideo_height;
	const u32 stride = rocketVideo_dualScreen ? frameBytes * 2 : frameBytes;
	const u8 *src = rotatingCubesLocation + ((u32)frame * stride);
	const u32 bottomSubFrame = rocketVideo_dualScreen ? 1 : 0;
	const u8 *bottomSrc = src + (bottomSubFrame * frameBytes);
	const bool top = rocketVideo_onTop && rocketVideo_topVisible;
	const bool bottom = rocketVideo_onBottom;
	u16 *topBand = (u16*)BG_GFX_SUB + (SCREEN_WIDTH * rocketVideo_videoYpos);
	u16 *bottomBand = (u16*)BG_GFX + (SCREEN_WIDTH * rocketVideo_videoYposBottom);
	const u16 *topBg = tex().bgSubBuffer() + (SCREEN_WIDTH * rocketVideo_videoYpos);

	if (rocketVideo_indexed) {
		if (!rocketVideo_interlaced) parity = 0;
		if (top)
			expandIndexedBand(topBand, src, parity);
		if (bottom)
			expandIndexedBand(bottomBand, bottomSrc, parity);
	} else if (rocketVideo_hasAlpha) {
		if (!rocketVideo_interlaced) parity = 0;
		if (top)
			blitAlphaBand(0, 0, (const u16*)src, topBand, topBg, frame, parity);
		if (bottom)
			blitAlphaBand(1, bottomSubFrame, (const u16*)bottomSrc, bottomBand,
				tex().bgMainBuffer() + (SCREEN_WIDTH * rocketVideo_videoYposBottom), frame, parity);
	} else if (rocketVideo_interlaced) {
		if (top)
			weaveVideoField(1, src, topBand, parity);
		if (bottom)
			weaveVideoField(0, bottomSrc, bottomBand, parity);
	} else {
		if (top) {
			// The GUI overlay has to land after the frame. A CPU copy: a blocking DMA transfer of
			// a whole frame would hold this handler, and the main thread with it, for far longer
			if (rocketVideo_guiRows) {
				tonccpy(topBand, src, frameBytes);
			} else {
				dmaCopyWordsAsynch(1, src, topBand, frameBytes);
			}
		}
		if (bottom)
			dmaCopyWordsAsynch(0, bottomSrc, bottomBand, frameBytes);
	}

	if (top && rocketVideo_guiRows) {
		overlayTopGui(topBand, topBg);
	}
}

// Resume playback after the band has been covered by box art or a background redraw.
void resumeRotatingCubesVideo(void) {
	const int oldIE = enterCriticalSection();
	rocketVideo_playVideo = true;
	rocketVideo_topVisible = true;
	rocketVideo_weaveRefill = true;
	leaveCriticalSection(oldIE);
}

// Set when a CPU blit (alpha or 8 BPP) ran past the end of vblank and into the next frame's scan.
static bool blitOverrun = false;
// Set when the last tick only laid down the opposite field, so this one must show a frame.
static bool alphaRefillDeferred = false;

static void advanceVideoFrame(void) {
	rocketVideo_prevFrame = rocketVideo_currentFrame;
	rocketVideo_currentFrame++;
	if (rocketVideo_currentFrame > rocketVideo_videoFrames) {
		rocketVideo_currentFrame = rocketVideo_loopFrame;
	}
	rocketVideo_field = !rocketVideo_field;
	rocketVideo_frameDelay = 0;
	rocketVideo_frameDelayEven = !rocketVideo_frameDelayEven;
	rocketVideo_loadFrame = false;
}

void playRotatingCubesVideo(void) {
	if (!rocketVideo_playVideo || !rocketVideo_loadFrame)
		return;

	// Transparent and 8 BPP videos are blitted by the CPU inside this handler. If the last blit ran
	// into the next frame, sit this vblank out so the main thread gets a whole frame to run:
	// otherwise the handler can keep re-entering and starve it. rocketVideo_loadFrame stays
	// set, so the same frame goes out on the next vblank. Skipping a frame instead would
	// leave an interlaced video filling the same field over and over.
	if ((rocketVideo_hasAlpha || rocketVideo_indexed) && blitOverrun) {
		blitOverrun = false;
		return;
	}

	// After the band has been painted over, an interlaced video only fills half of its
	// rows per frame, so lay down the opposite field first.
	if (rocketVideo_weaveRefill && alphaRefillDeferred) {
		// Asked again before the deferred frame went out: that frame goes first, so a refill
		// requested over and over still lets the video advance
		rocketVideo_weaveRefill = false;
		resetVideoAlphaTracking();
	} else if (rocketVideo_weaveRefill) {
		rocketVideo_weaveRefill = false;
		resetVideoAlphaTracking(); // What is on screen in the band is no longer known
		if (rocketVideo_interlaced) {
			const int other = (rocketVideo_prevFrame >= 0) ? rocketVideo_prevFrame : rocketVideo_currentFrame;
			blitVideoFrame(other, !rocketVideo_field);
			if (rocketVideo_hasAlpha) {
				// Two full alpha restores are too much for one vblank: rocketVideo_loadFrame
				// stays set, so the current frame goes out on the next one.
				blitOverrun = (REG_VCOUNT < 192);
				alphaRefillDeferred = true;
				return;
			}
		}
	} else if (rocketVideo_prevFrame >= 0 && rocketVideo_currentFrame < rocketVideo_prevFrame) {
		// Anything that slipped into the band unnoticed would otherwise stay until those
		// pixels turn opaque again, so restore the whole backdrop once per loop.
		resetVideoAlphaTracking();
	}

	blitVideoFrame(rocketVideo_currentFrame, rocketVideo_field);
	alphaRefillDeferred = false;
	if (rocketVideo_hasAlpha || rocketVideo_indexed) {
		blitOverrun = (REG_VCOUNT < 192);
	}

	advanceVideoFrame();
}

static int homeSettingsBrightnessOffset() {
	if (!ms().is3DSEnhanced())
		return 0;
	static const int dim[5] = {14, 10, 6, 3, 0};
	const int level = std::clamp(homeSettingsBrightness, 1, 5);
	return dim[level - 1];
}

static int homeSettingsAdjustedBrightness() {
	const int dim = homeSettingsBrightnessOffset();
	if (screenBrightness == 0)
		return -dim;
	if (tc().darkLoading())
		return -(dim + (screenBrightness * (31 - dim)) / 31);
	return (screenBrightness * (31 + dim)) / 31 - dim;
}

static void glFillRoundedRect(int x1, int y1, int x2, int y2, int radius, u16 color) {
	if (x2 < x1 || y2 < y1)
		return;
	const int width = x2 - x1 + 1;
	const int height = y2 - y1 + 1;
	const int r = std::min(radius, std::min(width / 2, height / 2));
	if (r <= 0) {
		glBoxFilled(x1, y1, x2, y2, color);
		return;
	}
	for (int y = y1; y <= y2; y++) {
		const int dy = std::min(y - y1, y2 - y);
		int inset = 0;
		if (dy < r) {
			const int d = r - dy;
			int dx = 0;
			while ((dx + 1) * (dx + 1) + d * d <= r * r)
				dx++;
			inset = r - dx - 1;
		}
		if (inset < 0)
			inset = 0;
		if (x1 + inset <= x2 - inset)
			glBoxFilled(x1 + inset, y, x2 - inset, y, color);
	}
}

static void glFillCircle(int cx, int cy, int radius, u16 color) {
	for (int dy = -radius; dy <= radius; dy++) {
		int dx = 0;
		while ((dx + 1) * (dx + 1) + dy * dy <= radius * radius)
			dx++;
		glBoxFilled(cx - dx, cy + dy, cx + dx, cy + dy, color);
	}
}

static void draw3DSSelectMenuIcon(int op, int x, int y, u16 col, bool disabled) {
	const u16 innerBg = disabled ? RGB15(29, 29, 30) : RGB15(31, 31, 31);
	if (op == 0) {
		// House (DSi Menu / 3DS HOME Menu)
		for (int i = 0; i < 6; i++) {
			glBoxFilled(x + 5 - i, y + i, x + 6 + i, y + i, col);
		}
		glBoxFilled(x + 2, y + 6, x + 9, y + 11, col);
		glBoxFilled(x + 4, y + 8, x + 7, y + 11, innerBg);
	} else if (op == 1) {
		// Gear (TWLMenu++ Settings) — clean 8-tooth 3DS gear
		glFillCircle(x + 5, y + 5, 4, col);
		glBoxFilled(x + 4, y + 0, x + 6, y + 11, col);
		glBoxFilled(x + 0, y + 4, x + 11, y + 6, col);
		glBoxFilled(x + 2, y + 1, x + 3, y + 2, col);
		glBoxFilled(x + 8, y + 1, x + 9, y + 2, col);
		glBoxFilled(x + 2, y + 8, x + 3, y + 9, col);
		glBoxFilled(x + 8, y + 8, x + 9, y + 9, col);
		glFillCircle(x + 5, y + 5, 2, innerBg);
	} else if (op == 2) {
		// DS Game Card (Slot-1 / SD)
		glFillRoundedRect(x + 1, y + 0, x + 10, y + 11, 1, col);
		glBoxFilled(x + 1, y + 10, x + 2, y + 11, innerBg); // chamfered bottom-left notch
		glBoxFilled(x + 3, y + 2, x + 8, y + 7, innerBg);   // cartridge label cutout
		if (disabled) {
			for (int i = 0; i < 10; i++) {
				glBoxFilled(x + 1 + i, y + 1 + i, x + 2 + i, y + 1 + i, col);
			}
		}
	} else if (op == 4) {
		// Open Book (Manual)
		glFillRoundedRect(x + 0, y + 1, x + 11, y + 10, 1, col);
		glBoxFilled(x + 1, y + 2, x + 4, y + 9, innerBg);
		glBoxFilled(x + 7, y + 2, x + 10, y + 9, innerBg);
		glBoxFilled(x + 5, y + 2, x + 6, y + 10, col);
		glBoxFilled(x + 2, y + 4, x + 3, y + 4, col);
		glBoxFilled(x + 2, y + 6, x + 3, y + 6, col);
		glBoxFilled(x + 8, y + 4, x + 9, y + 4, col);
		glBoxFilled(x + 8, y + 6, x + 9, y + 6, col);
	}
}

static void draw3DSPerGameOverlay() {
	// Clear dialogbox.grf's built-in hairline across the FULL inner width (no side ticks left),
	// preserving the rounded 3DS outer frame and built-in cool-gray footer strip.
	glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(0));
	glBoxFilled(19, 58, 233, 151, RGB15(31, 31, 31));

	// Subtle rounded mat around the 32x32 game icon at (24, 24)
	glFillRoundedRect(22, 22, 57, 57, 4, RGB15(25, 25, 27));
	glFillRoundedRect(23, 23, 56, 56, 3, RGB15(31, 31, 31));

	// Calm single header divider under the muted TID/SDK line
	glBoxFilled(26, 73, 228, 73, RGB15(26, 26, 28));
	glBoxFilled(26, 74, 228, 74, RGB15(31, 31, 31));

	// 3 spacious tactile 3DS setting pill cards (y = 79, 102, 125; h = 20; gap = 3)
	const bool showScrollbar = (perGame3DSTotal > 3);
	const int rowRight = showScrollbar ? 224 : 228;
	for (int v = 0; v < perGame3DSVisible; v++) {
		const int idx = perGame3DSFirst + v;
		const int y0 = 79 + v * 23;
		const int y1 = y0 + 19;
		const bool focused = (idx == perGame3DSFocus);

		if (focused) {
			// Signature 3DS glowing seafoam-mint collar
			glFillRoundedRect(24, y0 - 2, rowRight + 2, y1 + 2, 5, RGB15(10, 27, 21));
			glFillRoundedRect(25, y0 - 1, rowRight + 1, y1 + 1, 4, RGB15(19, 30, 26));
			glFillRoundedRect(26, y0, rowRight, y1, 3, RGB15(28, 31, 30));
			glBoxFilled(29, y0 + 1, rowRight - 3, y0 + 1, RGB15(31, 31, 31));

			// Crisp solid right chevron on focused toggle rows
			if (!perGame3DSIsAction[v]) {
				const u16 arr = RGB15(9, 22, 18);
				glBoxFilled(rowRight - 6, y0 + 7,  rowRight - 5, y0 + 7,  arr);
				glBoxFilled(rowRight - 5, y0 + 8,  rowRight - 4, y0 + 8,  arr);
				glBoxFilled(rowRight - 4, y0 + 9,  rowRight - 3, y0 + 10, arr);
				glBoxFilled(rowRight - 5, y0 + 11, rowRight - 4, y0 + 11, arr);
				glBoxFilled(rowRight - 6, y0 + 12, rowRight - 5, y0 + 12, arr);
			}
		} else {
			glFillRoundedRect(26, y0, rowRight, y1, 3, RGB15(25, 25, 27));
			glFillRoundedRect(27, y0 + 1, rowRight - 1, y1 - 1, 2, RGB15(31, 31, 31));
		}
	}

	// Minimal slim scrollbar when more than 3 settings exist
	if (showScrollbar) {
		const int trackTop = 79;
		const int trackBot = 144;
		const int trackH = trackBot - trackTop + 1;
		glBoxFilled(229, trackTop, 230, trackBot, RGB15(28, 28, 30));
		const int thumbH = std::max(14, (trackH * 3) / perGame3DSTotal);
		const int maxFirst = std::max(1, perGame3DSTotal - 3);
		const int thumbY = trackTop + ((trackH - thumbH) * perGame3DSFirst) / maxFirst;
		glBoxFilled(229, thumbY, 230, thumbY + thumbH - 1, RGB15(18, 20, 23));
	}
}

static void draw3DSSelectMenu() {
	// Use the exact same authentic 3DS dialog container & dim backdrop as perGameSettings (foto 2).
	drawDbox();

	// Clear dialogbox.grf's built-in perGameSettings hairline inside the white body only,
	// preserving the rounded 3DS outer bevel frame and built-in cool-gray footer strip.
	glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(0));
	glBoxFilled(24, 36, 232, 151, RGB15(31, 31, 31));
	// Clean header separator under "SELECT menu"
	glBoxFilled(28, 35, 226, 35, RGB15(26, 26, 28));
	glBoxFilled(28, 36, 226, 36, RGB15(31, 31, 31));

	// Tactile stacked 3DS pill buttons (41, 69, 97, 125 — h=24, gap=4)
	for (int i = 0; i < selectMenu3DSCount; i++) {
		const int y0 = 41 + i * 28;
		const int y1 = y0 + 23;
		const bool focused = (i == selectMenu3DSFocus);
		const bool disabled = selectMenu3DSDisabled[i];
		const int op = selectMenu3DSOps[i];

		if (focused) {
			// Authentic 3DS seafoam-mint glowing selection collar
			glFillRoundedRect(26, y0 - 2, 228, y1 + 2, 6, RGB15(10, 27, 21));
			glFillRoundedRect(27, y0 - 1, 227, y1 + 1, 5, RGB15(19, 30, 26));
			glFillRoundedRect(28, y0, 226, y1, 4, disabled ? RGB15(29, 30, 30) : RGB15(28, 31, 30));
			glBoxFilled(31, y0 + 1, 223, y0 + 1, RGB15(31, 31, 31));
		} else if (disabled) {
			glFillRoundedRect(28, y0, 226, y1, 4, RGB15(26, 26, 28));
			glFillRoundedRect(29, y0 + 1, 225, y1 - 1, 3, RGB15(29, 29, 30));
		} else {
			glFillRoundedRect(28, y0, 226, y1, 4, RGB15(24, 25, 27));
			glFillRoundedRect(29, y0 + 1, 225, y1 - 1, 3, RGB15(31, 31, 31));
			glBoxFilled(30, y1 - 2, 224, y1 - 2, RGB15(29, 29, 30));
		}

		// Crisp 12x12 icon on the left
		u16 iconCol = RGB15(13, 17, 21); // slate blue (matching top-left Home pill)
		if (op == 4) iconCol = RGB15(11, 18, 24); // soft sky-blue for Manual
		if (disabled) iconCol = RGB15(23, 23, 24);
		draw3DSSelectMenuIcon(op, 38, y0 + 6, iconCol, disabled);

		// Subtle right chevron on enabled rows
		if (!disabled) {
			const u16 chev = focused ? RGB15(9, 22, 18) : RGB15(19, 20, 22);
			for (int k = 0; k < 4; k++) {
				glBoxFilled(214 + k, y0 + 8 + k, 215 + k, y0 + 8 + k, chev);
				glBoxFilled(214 + k, y0 + 15 - k, 215 + k, y0 + 15 - k, chev);
			}
		}
	}
}

static void drawHomeSettingsSheet() {
	const u16 sheetBg = RGB15(31, 31, 31);
	const u16 border = RGB15(23, 24, 29);
	const u16 separator = RGB15(27, 28, 30);
	const u16 accent = RGB15(8, 20, 29);
	const u16 focusTint = RGB15(28, 30, 31);
	const u16 barOff = RGB15(25, 26, 29);
	const u16 trackOff = RGB15(22, 23, 27);
	const u16 chevronColor = RGB15(16, 18, 22);

	glBoxFilled(0, 24, 255, 191, sheetBg);
	glBoxFilled(0, 24, 255, 24, border);
	glBoxFilled(0, 25, 255, 25, RGB15(29, 29, 31));
	glBoxFilled(12, 44, 243, 44, border);
	glBoxFilled(12, 78, 243, 78, separator);
	glBoxFilled(12, 108, 243, 108, separator);
	glBoxFilled(12, 134, 243, 134, separator);
	glBoxFilled(12, 158, 243, 158, separator);

	if (homeSettingsFocus >= 0 && homeSettingsFocus < 4) {
		static const int rowTop[4] = {46, 79, 109, 135};
		static const int rowBot[4] = {77, 107, 133, 157};
		glFillRoundedRect(5, rowTop[homeSettingsFocus], 250, rowBot[homeSettingsFocus], 6, focusTint);
	}

	for (int i = 0; i < 5; i++) {
		const int x1 = 116 + (i * 26);
		const int y1 = 72 - (8 + (i * 3));
		glFillRoundedRect(x1, y1, x1 + 21, 72, 2, (i < homeSettingsBrightness) ? accent : barOff);
	}
	glBoxFilled(114, 73, 243, 73, RGB15(28, 28, 30));

	const int tx = 204;
	const int ty = 85;
	const int tw = 40;
	const int th = 18;
	glFillRoundedRect(tx, ty, tx + tw - 1, ty + th - 1, th / 2, homeSettingsSfxEnabled ? accent : trackOff);
	const int knobX = homeSettingsSfxEnabled ? (tx + tw - 10) : (tx + 10);
	glFillCircle(knobX, ty + (th / 2), 7, RGB15(29, 29, 31));
	glFillCircle(knobX, ty + (th / 2), 6, RGB15(31, 31, 31));

	for (int k = 0; k < 6; k++) {
		glBoxFilled(234 + k, 116 + k, 235 + k, 117 + k, chevronColor);
		glBoxFilled(234 + k, 126 - k, 235 + k, 127 - k, chevronColor);
		glBoxFilled(234 + k, 141 + k, 235 + k, 142 + k, chevronColor);
		glBoxFilled(234 + k, 151 - k, 235 + k, 152 - k, chevronColor);
	}

	const int okX1 = 176;
	const int okY1 = 164;
	const int okX2 = 244;
	const int okY2 = 186;
	glFillRoundedRect(okX1, okY1, okX2, okY2, 7, accent);
	glFillRoundedRect(okX1 + 1, okY1 + 1, okX2 - 1, okY2 - 1, 6, (homeSettingsFocus == 4) ? RGB15(21, 28, 31) : RGB15(25, 30, 31));
}

void vBlankHandler() {
	execQueue();		   // Execute any actions queued during last vblank.
	execDeferredIconUpdates(); // Update any icons queued during last vblank.
	loadDeferredIconPalettes();

	// Periodic palette repair. This has to sit up here with the other VRAM work:
	// glColorTableEXT unmaps VRAM E/F/G (texture palettes and main sprite) while it
	// copies, so running it further down -- after the video blit, the whole gl2d
	// list and before bottomBgRefresh's DMAs -- puts it past the end of vblank and
	// tears the screen once every REFRESH_EVERY_VBLANKS frames. Reading dbox_Ypos
	// before this frame's slide updates it only shifts the repair by one frame.
	// Skipped rather than clamped when out of blanking: the counter is left at the
	// threshold so the repair simply happens on the next vblank instead.
	if (vblankRefreshCounter >= REFRESH_EVERY_VBLANKS) {
		if (vramSafeToUnmap()) {
			if (showdialogbox && dbox_Ypos == -192) {
				// Reload the dialog box palettes here...
				reloadDboxPalette();
			} else if (!showdialogbox && !isIconStagingBusy() && swapOverrideSide3DS == 0 && swapGpuFence3DS == 0) {
				reloadIconPalettes();
			}
			vblankRefreshCounter = 0;
		}
	} else {
		vblankRefreshCounter++;
	}

	if (waitForNeedToPlayStopSound > 0) {
		waitForNeedToPlayStopSound++;
		if (waitForNeedToPlayStopSound == 5) {
			waitForNeedToPlayStopSound = 0;
		}
		needToPlayStopSound = false;
	}

	static bool updateFrame = true;
	static bool whiteScreenPrev = whiteScreen;
	static int currentBgPrev = currentBg;
	static bool showSTARTborderPrev = showSTARTborder;
	static bool displayGameIconsPrev = displayGameIcons;
	static bool showProgressIconPrev = showProgressIcon;
	static bool showProgressBarPrev = showProgressBar;
	static int progressBarLengthPrev = progressBarLength;
	static bool dbox_showIconPrev = dbox_showIcon;
	static int movingAppXposPrev = movingAppXpos;
	static int movingAppYposPrev = movingAppYpos;

	if (whiteScreenPrev != whiteScreen) {
		whiteScreenPrev = whiteScreen;
		updateFrame = true;
	}

	if (currentBgPrev != currentBg) {
		currentBgPrev = currentBg;
		updateFrame = true;
	}

	if (showSTARTborderPrev != showSTARTborder) {
		showSTARTborderPrev = showSTARTborder;
		updateFrame = true;
	}

	if (displayGameIconsPrev != displayGameIcons) {
		displayGameIconsPrev = displayGameIcons;
		updateFrame = true;
	}

	if (showProgressIconPrev != showProgressIcon) {
		showProgressIconPrev = showProgressIcon;
		updateFrame = true;
	}

	if (showProgressBarPrev != showProgressBar) {
		showProgressBarPrev = showProgressBar;
		updateFrame = true;
	}

	if (progressBarLengthPrev != progressBarLength) {
		progressBarLengthPrev = progressBarLength;
		updateFrame = true;
	}

	if (dbox_showIconPrev != dbox_showIcon) {
		dbox_showIconPrev = dbox_showIcon;
		updateFrame = true;
	}

	// Move title box/window closer to destination if moved
	if (ms().theme == TWLSettings::EThemeDSi && !draggingIcons && !scrollWindowTouched) {
		if (titleboxXpos[ms().secondaryDevice] > titleboxXdest[ms().secondaryDevice]) {
			titleboxXpos[ms().secondaryDevice] -= titleboxXspeed;
			if (titleboxXpos[ms().secondaryDevice] < titleboxXdest[ms().secondaryDevice]) {
				titleboxXpos[ms().secondaryDevice] = titleboxXdest[ms().secondaryDevice];
			}
			updateFrame = true;
		} else if (titleboxXpos[ms().secondaryDevice] < titleboxXdest[ms().secondaryDevice]) {
			titleboxXpos[ms().secondaryDevice] += titleboxXspeed;
			if (titleboxXpos[ms().secondaryDevice] > titleboxXdest[ms().secondaryDevice]) {
				titleboxXpos[ms().secondaryDevice] = titleboxXdest[ms().secondaryDevice];
			}
			updateFrame = true;
		}

		if (titlewindowXpos[ms().secondaryDevice] > titlewindowXdest[ms().secondaryDevice]) {
			titlewindowXpos[ms().secondaryDevice] -= std::max((titlewindowXpos[ms().secondaryDevice] - titlewindowXdest[ms().secondaryDevice]) / titleboxXspeed, 1);
			updateFrame = true;
		} else if (titlewindowXpos[ms().secondaryDevice] < titlewindowXdest[ms().secondaryDevice]) {
			titlewindowXpos[ms().secondaryDevice] += std::max((titlewindowXdest[ms().secondaryDevice] - titlewindowXpos[ms().secondaryDevice]) / titleboxXspeed, 1);
			updateFrame = true;
		}
	} else if (ms().theme != TWLSettings::EThemeSaturn) {
		if (titleboxXpos[ms().secondaryDevice] > titleboxXdest[ms().secondaryDevice]) {
			titleboxXpos[ms().secondaryDevice] -= std::max((titleboxXpos[ms().secondaryDevice] - titleboxXdest[ms().secondaryDevice]) / titleboxXspeed, 1);
			updateFrame = true;
		} else if (titleboxXpos[ms().secondaryDevice] < titleboxXdest[ms().secondaryDevice]) {
			titleboxXpos[ms().secondaryDevice] += std::max((titleboxXdest[ms().secondaryDevice] - titleboxXpos[ms().secondaryDevice]) / titleboxXspeed, 1);
			updateFrame = true;
		}

		if (titlewindowXpos[ms().secondaryDevice] > titlewindowXdest[ms().secondaryDevice]) {
			titlewindowXpos[ms().secondaryDevice] -= std::max((titlewindowXpos[ms().secondaryDevice] - titlewindowXdest[ms().secondaryDevice]) / titleboxXspeed, 1);
			updateFrame = true;
		} else if (titlewindowXpos[ms().secondaryDevice] < titlewindowXdest[ms().secondaryDevice]) {
			titlewindowXpos[ms().secondaryDevice] += std::max((titlewindowXdest[ms().secondaryDevice] - titlewindowXpos[ms().secondaryDevice]) / titleboxXspeed, 1);
			updateFrame = true;
		}
	} else if (titleboxXpos[ms().secondaryDevice] != titleboxXdest[ms().secondaryDevice]) { // In saturn theme just move instantly
		titleboxXpos[ms().secondaryDevice] = titleboxXdest[ms().secondaryDevice];
		titlewindowXpos[ms().secondaryDevice] = titlewindowXdest[ms().secondaryDevice];
		updateFrame = true;
	}

	if (ms().is3DSTheme() && rotatingCubesLoaded) {
		playRotatingCubesVideo();
	}

	if (fadeType) {
		if (!fadeDelay) {
			screenBrightness -= fadeSleep ? 1 : 1+((ms().theme<4 || ms().is3DSEnhanced()) && fadeSpeed);
			if (screenBrightness < 0)
				screenBrightness = 0;
		}
		if (!fadeSpeed) {
			fadeDelay++;
			if (fadeDelay == 3)
				fadeDelay = 0;
		} else {
			fadeDelay = 0;
		}
	} else {
		if (!fadeDelay) {
			screenBrightness += fadeSleep ? 1 : 1+((ms().theme<4 || ms().is3DSEnhanced()) && fadeSpeed);
			if (screenBrightness > 31)
				screenBrightness = 31;
		}
		if (!fadeSpeed) {
			fadeDelay++;
			if (fadeDelay == 3)
				fadeDelay = 0;
		} else {
			fadeDelay = 0;
		}
	}

	if (controlBottomBright)
		SetBrightness(0, homeSettingsAdjustedBrightness());
	if (controlTopBright && !ms().macroMode)
		SetBrightness(1, homeSettingsAdjustedBrightness());
	if (ms().is3DSEnhanced() && !controlTopBright && !ms().macroMode)
		SetBrightness(1, homeSettingsAdjustedBrightness());

	if (showdialogbox) {
		// Dialogbox moving into view...
		dboxInFrame = true;
		if (ms().is3DSEnhanced()) {
			dbox_movespeed = 0;
			if (dbox_Ypos != 0) {
				dbox_Ypos = 0;
				updateFrame = true;
			}
		}
		if (dbox_movespeed <= 1) {
			if (dbox_Ypos >= 0) {
				// dbox stopped
				if (!dboxStopped || dbox_Ypos != 0) {
					dboxStopped = true;
					dbox_movespeed = 0;
					dbox_Ypos = 0;
					bottomScreenBrightness = 127;
					REG_BLDY = (0b0100 << 1);
					updateFrame = true;
				}
			} else {
				// dbox moving into view
				dbox_movespeed = 1;
			}
		} else {
			// Dbox decel
			dboxStopped = false;
			dbox_movespeed -= 1.25;
			bottomScreenBrightness -= 7;
			if (bottomScreenBrightness < 127) {
				bottomScreenBrightness = 127;
			}
			if (bottomScreenBrightness > 231)
				REG_BLDY = 0;
			if (bottomScreenBrightness > 199 && bottomScreenBrightness <= 231)
				REG_BLDY = (0b0001 << 1);
			if (bottomScreenBrightness > 167 && bottomScreenBrightness <= 199)
				REG_BLDY = (0b0010 << 1);
			if (bottomScreenBrightness > 135 && bottomScreenBrightness <= 167)
				REG_BLDY = (0b0011 << 1);
			if (bottomScreenBrightness > 103 && bottomScreenBrightness <= 135)
				REG_BLDY = (0b0100 << 1);
		}
		if (dbox_movespeed) {
			dbox_Ypos += dbox_movespeed;
			updateFrame = true;
		}
	} else {
		// Dialogbox moving down...
		if (ms().is3DSEnhanced() || dbox_Ypos <= -192 || dbox_Ypos >= 192) {
			if (dboxStopped || dbox_Ypos != -192) {
				dboxInFrame = false;
				dboxStopped = false;
				dbox_movespeed = 22;
				dbox_Ypos = -192;
				bottomScreenBrightness = 255;
				REG_BLDY = 0;
				updateFrame = true;
			}
		} else {
			dbox_movespeed += 1;
			dbox_Ypos += dbox_movespeed;
			bottomScreenBrightness += 7;
			if (bottomScreenBrightness > 255) {
				bottomScreenBrightness = 255;
			}
			if (bottomScreenBrightness > 231)
				REG_BLDY = 0;
			if (bottomScreenBrightness > 199 && bottomScreenBrightness <= 231)
				REG_BLDY = (0b0001 << 1);
			if (bottomScreenBrightness > 167 && bottomScreenBrightness <= 199)
				REG_BLDY = (0b0010 << 1);
			if (bottomScreenBrightness > 135 && bottomScreenBrightness <= 167)
				REG_BLDY = (0b0011 << 1);
			if (bottomScreenBrightness > 103 && bottomScreenBrightness <= 135)
				REG_BLDY = (0b0100 << 1);

			updateFrame = true;
		}
	}

	if (!whiteScreen && dropDown && ms().theme == TWLSettings::EThemeDSi) { // perform dropdown anim in the DSi theme
		static constexpr float gravity = 0.375f;
		static constexpr float restitution = 0.37f;
		
		int i2 = CURPOS - 2;
		if (i2 < 0)
			i2 += 5;

		for (int i = i2, d = 0; i < i2 + 5; i++, d++) {
			if (dropDelay[d] > 0) continue; // Skip if not ready

			int b = i % 5;
			if (dropBounce[b] < 3) {
				dropSpeed[b] += gravity;

				if (dropDownY[b] + dropSpeed[b] >= 0.0f) { // We collided, now bounce
					dropDownY[b] = 0.0f;
					dropSpeed[b] *= -restitution;
					dropBounce[b]++;
				} else
					dropDownY[b] += dropSpeed[b]; // Otherwise, move Y

				// Update drawing position
				titleboxYposDropDown[b] = (int)(floorf(dropDownY[b]));
				updateFrame = true;
			}
			else if (dropBounce[b] < 4) { // Stop dropdown
				dropDownY[b] = 0.0f;
				titleboxYposDropDown[b] = 0;
				dropBounce[b]++;
			}
		}

		// Update delays
		for (int i = 0; i < 5; i++) {
			if (dropDelay[i] > 0)
				dropDelay[i]--;
		}
	}

	if (movingApp != -1 && ms().theme == TWLSettings::EThemeDSi && showMovingArrow) {
		if (movingArrowYdirection) {
			movingArrowYpos += 0.33;
			if (movingArrowYpos > 67)
				movingArrowYdirection = false;
		} else {
			movingArrowYpos -= 0.33;
			if (movingArrowYpos < 59)
				movingArrowYdirection = true;
		}
		updateFrame = true;
	}

	if (movingAppYposPrev != movingAppYpos) {
		movingAppYposPrev = movingAppYpos;
		updateFrame = true;
	}

	// The stylus drag moves the carried box horizontally without touching
	// anything else, so nothing above would mark the frame dirty.
	if (movingAppXposPrev != movingAppXpos) {
		movingAppXposPrev = movingAppXpos;
		updateFrame = true;
	}

	if (applaunchprep && titleboxYmovepos < 192) {
		titleboxYmovepos += 5;
		updateFrame = true;
	}

	if (ms().theme == TWLSettings::EThemeHBL) {
		// Back bubbles
		for (int i = 0; i < 4; i++) {
			backBubblesYpos[i]--;
			if (backBubblesYpos[i] < -16) {
				backBubblesYpos[i] = backBubblesYpos_def[i];
			}
		}
		// Front bubbles
		for (int i = 0; i < 3; i++) {
			frontBubblesYpos[i] -= 2;
			if (frontBubblesYpos[i] < -32) {
				frontBubblesYpos[i] = frontBubblesYpos_def[i];
			}
		}
		updateFrame = true;
	}

	// Blink colon once per second
	if (colonTimer >= 60) {
		colonTimer = 0;
		showColon = !showColon;
	}

	colonTimer++;

	if (showProgressIcon) {
		/*loadingSoundTimer++;

		if (loadingSoundTimer >= 60) {
			loadingSoundTimer = 0;
			mmEffectEx(&snd_loading);
		}*/

		progressAnimDelay++;
		if (progressAnimDelay == 3) {
			progressAnimNum++;
			if (progressAnimNum > 7)
				progressAnimNum = 0;
			progressAnimDelay = 0;
			updateFrame = true;
		}
	}

	if (displayGameIcons || dbox_showIcon) {
		// Playback animated icons
		const Grid3DSLayout &L = grid3DSLayout();
		const int winStart = ms().is3DSEnhanced()
			? (L.rows >= 4 ? 0 : grid3DSScrollCol[ms().secondaryDevice] * L.rows)
			: (CURPOS - ICON_GRID_MAX_OFFSET);
		const int winEnd = ms().is3DSEnhanced()
			? (L.rows >= 4 ? (GRID3DS_VISIBLE - 1) : (winStart + L.cols * L.rows - 1))
			: (CURPOS + ICON_GRID_MAX_OFFSET);
		const int pageItems = ms().is3DSEnhanced() ? MAX_PAGE_ITEMS : 40;
		if (ms().is3DSEnhanced()) {
			if (bnriconisDSi[CURPOS] && playBannerSequence(CURPOS) && !updateFrame) {
				updateFrame = true;
			}
			if (movingApp != -1 && bnriconisDSi[MOVING_APP_SLOT] && playBannerSequence(MOVING_APP_SLOT) && !updateFrame) {
				updateFrame = true;
			}
		} else {
			for (int i = 0; i < ((movingApp != -1) ? PAGE_ARRAY_SIZE : pageItems); i++) {
				if (i >= pageItems && i != MOVING_APP_SLOT)
					continue;
				if (bnriconisDSi[i] && playBannerSequence(i) && !updateFrame) {
					updateFrame = (displayGameIcons && (ms().theme != TWLSettings::EThemeSaturn)) ? ((i >= winStart && i <= winEnd) || i == MOVING_APP_SLOT) : (i == CURPOS);
				}
			}
		}
	}

	if (ms().is3DSEnhanced()) {
		if (selectMenu3DSActive || perGame3DSActive) updateFrame = true;
		if (swapGpuFence3DS > 0) updateFrame = true;
		// 1. Calm 3DS breathing mint pulse on selection cursor
		startBorderZoomAnimDelay++;
		if (startBorderZoomAnimDelay >= 10) {
			startBorderZoomAnimNum++;
			if (startBorderZoomAnimNum >= 4) {
				startBorderZoomAnimNum = 0;
			}
			startBorderZoomAnimDelay = 0;
			updateFrame = true;
		}
		// 2. Smooth 60 FPS horizontal column scroll easing
		const Grid3DSLayout &L = grid3DSLayout();
		const int dev = ms().secondaryDevice;
		const int maxScrollCol = grid3DSMaxScrollCol(last_used_box);
		grid3DSScrollCol[dev] = std::clamp(grid3DSScrollCol[dev], 0, maxScrollCol);
		const int committedCol = grid3DSScrollCol[dev];
		const int easeCol = (swapEaseTargetCol3DS >= 0) ? std::clamp((int)swapEaseTargetCol3DS, 0, maxScrollCol) : committedCol;
		int targetScrollPx = easeCol * L.pitchX;
		if (swapActiveDir3DS > 0) {
			targetScrollPx = std::min(targetScrollPx, committedCol * L.pitchX + L.pitchX - 1);
		} else if (swapActiveDir3DS < 0) {
			targetScrollPx = std::max(targetScrollPx, std::max(0, (committedCol - 1) * L.pitchX + 1));
		} else if (swapEaseTargetCol3DS >= 0) {
			const int loPx = std::max(0, (committedCol - 1) * L.pitchX + 1);
			const int hiPx = std::min(maxScrollCol * L.pitchX, (committedCol + 1) * L.pitchX - 1);
			if (hiPx >= loPx)
				targetScrollPx = std::clamp(targetScrollPx, loPx, hiPx);
		}
		const bool waitSwap = (pendingScrollCol3DS >= 0);
		if (grid3DSScrollDrag) {
			updateFrame = true;
		} else if (!waitSwap && cursor3DSSnap) {
			grid3DSScrollPx[dev] = committedCol * L.pitchX;
		} else if (!waitSwap && grid3DSScrollPx[dev] != targetScrollPx) {
			const int diff = targetScrollPx - grid3DSScrollPx[dev];
			int step = diff / 3;
			if (step == 0) step = (diff > 0) ? 1 : -1;
			grid3DSScrollPx[dev] += step;
			updateFrame = true;
		}
		// 3. Smooth 60 FPS glowing cursor glide between tiles
		const int targetTx = L.originX + (CURPOS / L.rows) * L.pitchX - grid3DSScrollPx[dev];
		const int targetTy = L.originY + (CURPOS % L.rows) * L.pitchY;
		if (waitSwap) {
			// Hold cursor/slide until atomic main+peek VRAM upload commits
		} else if (cursor3DSSnap) {
			cursor3DSDrawX = targetTx;
			cursor3DSDrawY = targetTy;
			cursor3DSSnap = false;
			updateFrame = true;
		} else if (grid3DSScrollDrag || grid3DSScrollPx[dev] != targetScrollPx) {
			if (cursor3DSDrawX != targetTx || cursor3DSDrawY != targetTy) {
				cursor3DSDrawX = targetTx;
				cursor3DSDrawY = targetTy;
				updateFrame = true;
			}
		} else if (cursor3DSDrawX != targetTx || cursor3DSDrawY != targetTy) {
			const int dx = targetTx - cursor3DSDrawX;
			const int dy = targetTy - cursor3DSDrawY;
			if (dx != 0) {
				int sx = dx / 2;
				if (sx == 0) sx = (dx > 0) ? 1 : -1;
				cursor3DSDrawX += sx;
			}
			if (dy != 0) {
				int sy = dy / 2;
				if (sy == 0) sy = (dy > 0) ? 1 : -1;
				cursor3DSDrawY += sy;
			}
			updateFrame = true;
		}
		// 4. Auto-decay pressed UI highlight flash
		if (pressed3DSUITimer > 0) {
			pressed3DSUITimer--;
			if (pressed3DSUITimer == 0) {
				pressed3DSUI = 0;
			}
			updateFrame = true;
		}
		if (zoomAnimActive) {
			if (!hasPendingIconUpdates()) {
				zoomAnimFrame++;
				if (zoomAnimFrame >= ZOOM_ANIM_FRAMES) {
					zoomAnimActive = false;
					zoomAnimFrame = 0;
					cursor3DSSnap = true;
				}
			}
			updateFrame = true;
		}
		if (folderOpenAnimActive)
			updateFrame = true;
	} else if (startBorderZoomOut) {
		if (useRumble) {
			rumblePos = !rumblePos;
			my_setRumble(rumblePos);
		}
		startBorderZoomAnimNum++;
		if (startBorderZoomAnimSeq[startBorderZoomAnimNum] == 0) {
			if (useRumble) {
				rumblePos = false;
				my_setRumble(rumblePos);
			}
			startBorderZoomAnimNum = 0;
			startBorderZoomOut = false;
		}
		updateFrame = true;
	} else {
		startBorderZoomAnimNum = 0;
	}

	// if (applaunchprep && ms().theme == TWLSettings::EThemeDSi && launchDotDoFrameChange) {
	// 	launchDotFrame[0]--;
	// 	if (launchDotCurrentChangingFrame >= 1)
	// 		launchDotFrame[1]--;
	// 	if (launchDotCurrentChangingFrame >= 2)
	// 		launchDotFrame[2]--;
	// 	if (launchDotCurrentChangingFrame >= 3)
	// 		launchDotFrame[3]--;
	// 	if (launchDotCurrentChangingFrame >= 4)
	// 		launchDotFrame[4]--;
	// 	if (launchDotCurrentChangingFrame >= 5)
	// 		launchDotFrame[5]--;
	// 	if (launchDotCurrentChangingFrame >= 6)
	// 		launchDotFrame[6]--;
	// 	if (launchDotCurrentChangingFrame >= 7)
	// 		launchDotFrame[7]--;
	// 	if (launchDotCurrentChangingFrame >= 8)
	// 		launchDotFrame[8]--;
	// 	if (launchDotCurrentChangingFrame >= 9)
	// 		launchDotFrame[9]--;
	// 	if (launchDotCurrentChangingFrame >= 10)
	// 		launchDotFrame[10]--;
	// 	if (launchDotCurrentChangingFrame >= 11)
	// 		launchDotFrame[11]--;
	// 	for (int i = 0; i < 12; i++) {
	// 		if (launchDotFrame[i] < 0)
	// 			launchDotFrame[i] = 0;
	// 	}
	// 	launchDotCurrentChangingFrame++;
	// 	if (launchDotCurrentChangingFrame > 11)
	// 		launchDotCurrentChangingFrame = 11;
	// }
	// if (applaunchprep && ms().theme == TWLSettings::EThemeDSi)
	// 	launchDotDoFrameChange = !launchDotDoFrameChange;

	if (homeSettingsSheetRedraw) {
		updateFrame = true;
		homeSettingsSheetRedraw = false;
	}

	if (updateFrame) {
		glBegin2D();

		int bg_R = bottomScreenBrightness / 8;
		int bg_G = (bottomScreenBrightness / 8);
		int bg_B = (bottomScreenBrightness / 8);

		if (!invertedColors) {
			glColor(RGB15(bg_R, bg_G, bg_B));
		}

		if (ms().theme == TWLSettings::EThemeHBL) {
			// Back bubbles
			int bubbleXpos = 16;
			for (int i = 0; i < 4; i++) {
				glSprite(bubbleXpos, backBubblesYpos[i], GL_FLIP_NONE, &hblBubbles[3]);
				bubbleXpos += 64;
			}
			// Front bubbles
			bubbleXpos = 32;
			for (int i = 0; i < 3; i++) {
				glSprite(bubbleXpos, frontBubblesYpos[i], GL_FLIP_NONE, &hblBubbles[4]);
				glSprite(bubbleXpos+16, frontBubblesYpos[i], GL_FLIP_NONE, &hblBubbles[5]);
				glSprite(bubbleXpos, frontBubblesYpos[i]+16, GL_FLIP_NONE, &hblBubbles[6]);
				glSprite(bubbleXpos+16, frontBubblesYpos[i]+16, GL_FLIP_NONE, &hblBubbles[7]);
				bubbleXpos += 64;
			}
		}

		if (ms().theme == TWLSettings::EThemeDSi) {
			int bipXpos = 27;
			glSprite(16 + titlewindowXpos[ms().secondaryDevice], 171, GL_FLIP_NONE,
				 tex().scrollwindowImage());
			for (int i = 0; i < 40; i++) {
				if (i < spawnedtitleboxes) {
					if (bnrSysSettings[i]) {
						glSprite(bipXpos, 178, GL_FLIP_NONE, &tex().bipsImage()[2]);
					} else {
						glSprite(bipXpos, 178, GL_FLIP_NONE, tex().bipsImage());
					}
				} else {
					glSprite(bipXpos, 178, GL_FLIP_NONE, &tex().bipsImage()[1]);
				}
				bipXpos += 5;
			}
			glSprite(16 + titlewindowXpos[ms().secondaryDevice], 171, GL_FLIP_NONE,
				 &tex().buttonarrowImage()[2 + scrollWindowTouched]);
			glSprite(0, 171, GL_FLIP_NONE, &tex().buttonarrowImage()[0 + buttonArrowTouched[0]]);
			glSprite(224, 171, GL_FLIP_H, &tex().buttonarrowImage()[0 + buttonArrowTouched[1]]);
			glSprite(66 - titleboxXpos[ms().secondaryDevice], 81, GL_FLIP_NONE, tex().braceImage());
		}

		if (displayGameIcons) {
			// for (int i = 0; i < 11; i++) {
			// 		glSprite(76 + launchDotX[i], 69 + launchDotY[i], GL_FLIP_NONE,
			// 			&tex().launchdotImage()[5 & 15]);

			// 			//  &tex().launchdotImage()[(launchDotFrame[i]) & 15]);
			// 		if (launchDotX[i] == 0)
			// 			launchDotXMove[i] = true;
			// 		if (launchDotX[i] == 88)
			// 			launchDotXMove[i] = false;
			// 		if (launchDotY[i] == 0)
			// 			launchDotYMove[i] = true;
			// 		if (launchDotY[i] == 88)
			// 			launchDotYMove[i] = false;
			// 		if (launchDotXMove[i] == false) {
			// 			launchDotX[i]--;
			// 		} else if (launchDotXMove[i] == true) {
			// 			launchDotX[i]++;
			// 		}
			// 		if (launchDotYMove[i] == false) {
			// 			launchDotY[i]--;
			// 		} else if (launchDotYMove[i] == true) {
			// 			launchDotY[i]++;
			// 		}
			// }

		if (ms().is3DSEnhanced()) {
			// Authentic 3DS HOME Menu zoomable 1..6-row grid layout with smooth 60 FPS slide easing
			const Grid3DSLayout &L = grid3DSLayout();
			const int dev = ms().secondaryDevice;
			const int scrollCol = grid3DSScrollCol[dev];
			const int scrollPx = grid3DSScrollPx[dev];
			const int firstIdx = scrollCol * L.rows;
			const bool direct40 = true;
			const bool zAnim = zoomAnimActive;
			const int zE = zAnim ? kZoomEase[std::clamp(zoomAnimFrame, 0, ZOOM_ANIM_FRAMES)] : 256;
			const Grid3DSLayout &FL = zoomAnimFromL;
			// Snap intermediate morph sizes to even integers so icons stay dead-center with zero 1px wobble
			const int rawTileSize = zAnim ? (FL.tileSize + (((L.tileSize - FL.tileSize) * zE) >> 8)) : L.tileSize;
			const int rawIconSize = zAnim ? (FL.iconSize + (((L.iconSize - FL.iconSize) * zE) >> 8)) : L.iconSize;
			const int curTileSize = zAnim ? ((rawTileSize + 1) & ~1) : rawTileSize;
			const int curIconSize = zAnim ? ((rawIconSize + 1) & ~1) : rawIconSize;
			const int curIconOff  = (curTileSize - curIconSize) / 2;
			const s32 tileScale = (curTileSize * inttof32(1)) / 40;
			const int tilePad = (2 * curTileSize) / 40;
			const int tileSpriteSpan = curTileSize + tilePad;
			auto drawTileBox = [&](int bx, int by, const glImage *spr) {
				if (curTileSize == 40) glSprite(bx - 2, by - 2, GL_FLIP_NONE, spr);
				else glSpriteScale(bx - tilePad, by - tilePad, tileScale, GL_FLIP_NONE, spr);
			};

			// Dynamic scrollable tray endcaps:
			// Tray stays seamlessly open edge-to-edge on sides that still have more columns/pages,
			// and only closes with a crisp rounded endcap at the true start/end boundary!
			const int pageItems = MAX_PAGE_ITEMS;
			const int maxColIdx = std::max(L.cols - 1, last_used_box / L.rows);
			const int toTrayLeftX = (PAGENUM == 0) ? (L.originX - 9 - scrollPx) : -100;
			const int toTrayRightX = (file_count <= (PAGENUM + 1) * pageItems)
				? (L.originX + maxColIdx * L.pitchX + L.tileSize + 12 - scrollPx)
				: 400;
			int trayLeftX = toTrayLeftX;
			int trayRightX = toTrayRightX;
			if (zoomModeSwapping) {
				// Keep tray, bottom Open bar, and arrows steady while VRAM banks resize for 3<->4.
			} else if (zAnim) {
				const int fromMaxColIdx = std::max(FL.cols - 1, last_used_box / FL.rows);
				const int fromTrayLeftX = (PAGENUM == 0) ? (FL.originX - 9 - zoomAnimFromScrollPx) : -100;
				const int fromTrayRightX = (file_count <= (PAGENUM + 1) * pageItems)
					? (FL.originX + fromMaxColIdx * FL.pitchX + FL.tileSize + 12 - zoomAnimFromScrollPx)
					: 400;
				trayLeftX = fromTrayLeftX + (((toTrayLeftX - fromTrayLeftX) * zE) >> 8);
				trayRightX = fromTrayRightX + (((toTrayRightX - fromTrayRightX) * zE) >> 8);
			}
			const int dimBri = invertedColors ? 31 : (bottomScreenBrightness / 8);
			auto dimCol = [&](u16 c) -> u16 {
				if (dimBri >= 31) return c;
				const int r = ((c & 31) * dimBri) >> 5;
				const int g = (((c >> 5) & 31) * dimBri) >> 5;
				const int b = (((c >> 10) & 31) * dimBri) >> 5;
				return RGB15(r, g, b);
			};
			{
				static const u8 kTrayCut[10] = {10, 7, 5, 3, 2, 2, 1, 1, 0, 0};
				const u16 gutterCol = dimCol(RGB15(28, 28, 29)); // matches bottom.grf (224,224,232)
				const u16 grooveCol = dimCol(RGB15(27, 27, 28)); // matches bottom.grf (216,216,224)
				const u16 borderCol = dimCol(RGB15(25, 25, 27)); // matches bottom.grf (200,200,216)
				const u16 bevelCol  = dimCol(RGB15(31, 31, 31)); // matches bottom.grf (248,248,255)
				glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(0));

				// Left rounded endcap (visible only near the true start of the list)
				if (trayLeftX > -12) {
					const int lx = trayLeftX;
					if (lx > 1) {
						glBoxFilled(0, 25, std::min(lx - 2, 255), 163, gutterCol);
					}
					if (lx >= 0 && lx < 256) {
						glBoxFilled(lx, 36, lx, 152, borderCol);
						if (lx + 1 < 256) glBoxFilled(lx + 1, 36, lx + 1, 152, bevelCol);
						if (lx - 1 >= 0)  glBoxFilled(lx - 1, 36, lx - 1, 152, grooveCol);
					}
					for (int dy = 0; dy < 10; dy++) {
						const int cut = kTrayCut[dy];
						const int bx = lx + cut;
						const int yt = 26 + dy;
						const int yb = 162 - dy;
						if (bx > 1) {
							const int maskEnd = std::min(bx - 2, 255);
							glBoxFilled(0, yt, maskEnd, yt, gutterCol);
							glBoxFilled(0, yb, maskEnd, yb, gutterCol);
						}
						if (bx - 1 >= 0 && bx - 1 < 256) {
							glBoxFilled(bx - 1, yt, bx - 1, yt, grooveCol);
							glBoxFilled(bx - 1, yb, bx - 1, yb, grooveCol);
						}
						if (bx >= 0 && bx < 256) {
							glBoxFilled(bx, yt, bx, yt, borderCol);
							glBoxFilled(bx, yb, bx, yb, borderCol);
						}
						if (bx + 1 >= 0 && bx + 1 < 256) {
							glBoxFilled(bx + 1, yt, bx + 1, yt, bevelCol);
							glBoxFilled(bx + 1, yb, bx + 1, yb, bevelCol);
						}
					}
				}

				// Right rounded endcap (visible only near the true end of the list)
				if (trayRightX < 268) {
					const int rx = trayRightX;
					if (rx < 254) {
						glBoxFilled(std::max(rx + 2, 0), 25, 255, 163, gutterCol);
					}
					if (rx >= 0 && rx < 256) {
						glBoxFilled(rx, 36, rx, 152, borderCol);
						if (rx - 1 >= 0)  glBoxFilled(rx - 1, 36, rx - 1, 152, bevelCol);
						if (rx + 1 < 256) glBoxFilled(rx + 1, 36, rx + 1, 152, grooveCol);
					}
					for (int dy = 0; dy < 10; dy++) {
						const int cut = kTrayCut[dy];
						const int bx = rx - cut;
						const int yt = 26 + dy;
						const int yb = 162 - dy;
						if (bx < 254) {
							const int maskStart = std::max(bx + 2, 0);
							glBoxFilled(maskStart, yt, 255, yt, gutterCol);
							glBoxFilled(maskStart, yb, 255, yb, gutterCol);
						}
						if (bx + 1 >= 0 && bx + 1 < 256) {
							glBoxFilled(bx + 1, yt, bx + 1, yt, grooveCol);
							glBoxFilled(bx + 1, yb, bx + 1, yb, grooveCol);
						}
						if (bx >= 0 && bx < 256) {
							glBoxFilled(bx, yt, bx, yt, borderCol);
							glBoxFilled(bx, yb, bx, yb, borderCol);
						}
						if (bx - 1 >= 0 && bx - 1 < 256) {
							glBoxFilled(bx - 1, yt, bx - 1, yt, bevelCol);
							glBoxFilled(bx - 1, yb, bx - 1, yb, bevelCol);
						}
					}
				}
			}
			// Restore dimmed tint after glBoxFilled overwrote glColor (keeps tiles dimmed evenly behind SELECT menu)
			if (!invertedColors) {
				glColor(RGB15(dimBri, dimBri, dimBri));
			}

			const int drawColStart = -1;
			const int drawColEnd = L.cols;
			if (zoomModeSwapping) {
				// Keep tray, bottom Open bar, and arrows steady while VRAM banks resize for 3<->4.
			} else if (zAnim) {
				const int clipL = std::max(0, trayLeftX + 1);
				const int clipR = std::min(256, trayRightX - 1);
				const int winStart = firstIdx;
				const int winEnd = firstIdx + L.cols * L.rows - 1;
				for (int i = 0; i < pageItems; i++) {
					if (i > last_used_box)
						break;
					const int oldX = FL.originX + (i / FL.rows) * FL.pitchX - zoomAnimFromScrollPx;
					const int oldY = FL.originY + (i % FL.rows) * FL.pitchY;
					const int newX = L.originX + (i / L.rows) * L.pitchX - scrollPx;
					const int newY = L.originY + (i % L.rows) * L.pitchY;
					const int tx = oldX + (((newX - oldX) * zE) >> 8);
					const int ty = oldY + (((newY - oldY) * zE) >> 8);
					if (tx + tileSpriteSpan <= clipL || tx - tilePad >= clipR || ty + curTileSize <= 22 || ty >= 168)
						continue;

					const int relCol = (i / L.rows) - scrollCol;
					const int relRow = i % L.rows;
					const bool inMain = (i >= winStart && i <= winEnd);
					const bool isLP = (!direct40 && relCol == -1 && relRow < L.rows);
					const bool isRP = (!direct40 && relCol == L.cols && relRow < L.rows);

					if (i < spawnedtitleboxes) {
						if (isDirectory[i]) {
							const bool isBack = (PAGENUM == 0 && backFound && i == 0);
							if (isBack && tex().folderBackImage()) {
								drawTileBox(tx, ty, tex().folderBackImage());
							} else {
								drawTileBox(tx, ty, tex().folderImage());
								if (customIcon[i]) {
									if (direct40) drawIconDirectScaled(tx + curIconOff, ty + curIconOff, i, curIconSize);
									else if (isLP) drawIconPeekScaled(tx + curIconOff, ty + curIconOff, i, ICON_PEEK_LEFT_BANK(relRow), curIconSize);
									else if (isRP) drawIconPeekScaled(tx + curIconOff, ty + curIconOff, i, ICON_PEEK_RIGHT_BANK(relRow), curIconSize);
									else if (inMain) drawIconScaled(tx + curIconOff, ty + curIconOff, i, curIconSize);
								}
							}
						} else if (!applaunchprep || CURPOS != i) {
							drawTileBox(tx, ty, tex().boxfullImage());
							if (bnrSysSettings[i]) {
								glSpriteScale(tx + curIconOff, ty + curIconOff, (curIconSize * inttof32(1)) / 64, GL_FLIP_NONE, &tex().settingsImage()[1]);
							} else if (direct40) {
								drawIconDirectScaled(tx + curIconOff, ty + curIconOff, i, curIconSize);
							} else if (isLP) {
								drawIconPeekScaled(tx + curIconOff, ty + curIconOff, i, ICON_PEEK_LEFT_BANK(relRow), curIconSize);
							} else if (isRP) {
								drawIconPeekScaled(tx + curIconOff, ty + curIconOff, i, ICON_PEEK_RIGHT_BANK(relRow), curIconSize);
							} else if (inMain) {
								drawIconScaled(tx + curIconOff, ty + curIconOff, i, curIconSize);
							}
						}
					} else if (!ms().hideEmptyBoxes) {
						drawTileBox(tx, ty, tex().boxemptyImage());
					}
				}
			} else for (int col = drawColStart; col <= drawColEnd; col++) {
				for (int row = 0; row < L.rows; row++) {
					const int i = firstIdx + col * L.rows + row;
					if (i < 0 || i >= pageItems)
						continue;
					// In 5/6-row views, never draw empty trailing tiles beyond the 40-item page.
					const bool isLeftPeek = (!direct40 && col == -1);
					const bool isRightPeek = (!direct40 && col == L.cols);
					const bool useSwapLeft = (!direct40 && swapOverrideSide3DS == 1 && col == 0);
					const bool useSwapRight = (!direct40 && swapOverrideSide3DS == -1 && col == L.cols - 1);
					const int tx = L.originX + (scrollCol + col) * L.pitchX - scrollPx;
					const int ty = L.originY + row * L.pitchY;
					// Clip cleanly against the live scrolling tray endcaps using full sprite bounds
					const int clipL = std::max(0, trayLeftX + 1);
					const int clipR = std::min(256, trayRightX - 1);
					if (tx + tileSpriteSpan <= clipL || tx - tilePad >= clipR)
						continue;

					if (movingApp != -1 && i == movingApp - PAGENUM * pageItems) {
						if (!ms().hideEmptyBoxes)
							drawTileBox(tx, ty, tex().boxemptyImage());
						continue;
					}

					if (i < spawnedtitleboxes) {
						if (isDirectory[i]) {
							const bool isBack = (PAGENUM == 0 && backFound && i == 0);
							if (isBack && tex().folderBackImage()) {
								drawTileBox(tx, ty, tex().folderBackImage());
							} else {
								drawTileBox(tx, ty, tex().folderImage());
								if (customIcon[i]) {
									if (direct40) drawIconDirectScaled(tx + L.iconOff, ty + L.iconOff, i, L.iconSize);
									else if (isLeftPeek || useSwapLeft) drawIconPeekScaled(tx + L.iconOff, ty + L.iconOff, i, ICON_PEEK_LEFT_BANK(row), L.iconSize);
									else if (isRightPeek || useSwapRight) drawIconPeekScaled(tx + L.iconOff, ty + L.iconOff, i, ICON_PEEK_RIGHT_BANK(row), L.iconSize);
									else drawIconScaled(tx + L.iconOff, ty + L.iconOff, i, L.iconSize);
								}
							}
						} else if (!applaunchprep || CURPOS != i) {
							drawTileBox(tx, ty, tex().boxfullImage());
							if (bnrSysSettings[i]) {
								glSpriteScale(tx + L.iconOff, ty + L.iconOff, (L.iconSize * inttof32(1)) / 64, GL_FLIP_NONE, &tex().settingsImage()[1]);
							} else if (direct40) {
								drawIconDirectScaled(tx + L.iconOff, ty + L.iconOff, i, L.iconSize);
							} else if (isLeftPeek || useSwapLeft) {
								drawIconPeekScaled(tx + L.iconOff, ty + L.iconOff, i, ICON_PEEK_LEFT_BANK(row), L.iconSize);
							} else if (isRightPeek || useSwapRight) {
								drawIconPeekScaled(tx + L.iconOff, ty + L.iconOff, i, ICON_PEEK_RIGHT_BANK(row), L.iconSize);
							} else {
								drawIconScaled(tx + L.iconOff, ty + L.iconOff, i, L.iconSize);
							}
						}
					} else if (!ms().hideEmptyBoxes) {
						drawTileBox(tx, ty, tex().boxemptyImage());
					}
				}
			}

			// Carried app while dragging a tile to another slot
			if (movingApp != -1) {
				const int mx = movingAppXpos;
				const int my = movingAppYpos;
				glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(1));
				glBoxFilled(mx + tilePad + 2, my + tilePad + 3, mx + L.tileSize + 2, my + L.tileSize + 3, RGB15(20, 20, 21));
				if (movingAppIsDir) {
					drawTileBox(mx + tilePad, my + tilePad, tex().folderImage());
					if (customIcon[MOVING_APP_SLOT])
						drawIconScaled(mx + tilePad + L.iconOff, my + tilePad + L.iconOff, -1, L.iconSize);
				} else {
					drawTileBox(mx + tilePad, my + tilePad, tex().boxfullImage());
					if (bnrSysSettings[MOVING_APP_SLOT]) {
						glSpriteScale(mx + tilePad + L.iconOff, my + tilePad + L.iconOff, (L.iconSize * inttof32(1)) / 64, GL_FLIP_NONE, &tex().settingsImage()[1]);
					} else {
						drawIconScaled(mx + tilePad + L.iconOff, my + tilePad + L.iconOff, -1, L.iconSize);
					}
				}
				glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(0));
			}

			// Folder-open zoom animation
			if (folderOpenAnimActive && tex().folderImage()) {
				const int frame = std::clamp(folderOpenAnimFrame, 0, 11);
				const s32 scale = (L.tileSize * inttof32(1)) / 40 + (frame + 1) * inttof32(1) / 12;
				const int sz = ((L.tileSize + 4) * (frame + 13)) / 12;
				const int cx = folderOpenAnimX + (L.tileSize + 4) / 2;
				const int cy = folderOpenAnimY + (L.tileSize + 4) / 2;
				glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(2));
				glSpriteScale(cx - sz / 2, cy - sz / 2, scale, GL_FLIP_NONE, tex().folderImage());
				glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(0));
			}

			const bool emptySlot = CURPOS >= spawnedtitleboxes;
			const bool manualDisabled = emptySlot || isDirectory[CURPOS] || ms().kioskMode || !isValid[CURPOS] || isTwlm[CURPOS];
			if (manualDisabled) {
				// Authentic 3DS HOME Menu: hide the divider and "Manual" button,
				// expanding "Open" to full width (0..255) with matching satin gradient
				// (stay drawn & dimmed behind SELECT menu so the old divider never leaks).
				glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(0));
				glBoxFilled(0, 168, 255, 168, dimCol(RGB15(31, 31, 31)));
				glBoxFilled(0, 169, 255, 178, dimCol(RGB15(30, 30, 31)));
				glBoxFilled(0, 179, 255, 179, dimCol(RGB15(30, 30, 30)));
				glBoxFilled(0, 180, 255, 191, dimCol(RGB15(29, 29, 30)));

				// Exact 30x14 antialiased "Open" glyph mask extracted from bottom.png
				static const u64 kOpenLabel3DS[14] = {
					0x000000000001a40ULL, 0x00000000000b5e0ULL,
					0x01000400001c038ULL, 0x1ff4bf02fb2401cULL,
					0x3439c2870b3000cULL, 0x702a80c9033000dULL,
					0x7026ffdd073000cULL, 0x702800cd072801cULL,
					0x7029c18a071d034ULL, 0x7028bb43af07ae0ULL,
					0x101414005700640ULL, 0x000000000700000ULL,
					0x000000000700000ULL, 0x000000000000000ULL,
				};
				static const u16 kOpenShadesActive[4] = {
					0, RGB15(25, 25, 26), RGB15(18, 19, 20), RGB15(12, 13, 14)
				};
				static const u16 kOpenShadesDim[4] = {
					0, RGB15(28, 28, 29), RGB15(25, 25, 26), RGB15(22, 22, 23)
				};
				const u16 *shades = emptySlot ? kOpenShadesDim : kOpenShadesActive;
				constexpr int openX = 113; // centered in 256px (128 - 15)
				constexpr int openY = 172;
				for (int ry = 0; ry < 14; ry++) {
					const u64 bits = kOpenLabel3DS[ry];
					int rx = 0;
					while (rx < 30) {
						const int lv = (int)((bits >> (rx * 2)) & 3);
						if (lv == 0) {
							rx++;
							continue;
						}
						int rxEnd = rx;
						while (rxEnd + 1 < 30 && (int)((bits >> ((rxEnd + 1) * 2)) & 3) == lv) {
							rxEnd++;
						}
						glBoxFilled(openX + rx, openY + ry, openX + rxEnd, openY + ry, dimCol(shades[lv]));
						rx = rxEnd + 1;
					}
				}
				if (!invertedColors) {
					glColor(RGB15(dimBri, dimBri, dimBri));
				}
			}

			// Pressed-state visual feedback overlays (bottom buttons + top-right zoom halves)
			if (dbox_Ypos == -192) {
				if (pressed3DSUI >= 1 && pressed3DSUI <= 2 && pressed3DSUITimer > 0) {
					glPolyFmt(POLY_ALPHA(6) | POLY_CULL_NONE | POLY_ID(1));
					const u16 tint = RGB15(16, 23, 30);
					if (pressed3DSUI == 1 && !manualDisabled) {
						glBoxFilled(0, 168, 91, 191, tint); // Manual pressed
					} else if (pressed3DSUI == 2 && !emptySlot) {
						glBoxFilled(manualDisabled ? 0 : 93, 168, 255, 191, tint); // Open pressed (full width when no Manual)
					}
					glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(0));
				}
				// Subtle pressed highlight only on the tapped half of the top-right 3DS Zoom pill (x=213..255).
				// Never paint an opaque dim box over the icons so both icons stay crisp at every zoom level.
				if ((pressed3DSUI == 6 || pressed3DSUI == 7) && pressed3DSUITimer > 0) {
					glPolyFmt(POLY_ALPHA(5) | POLY_CULL_NONE | POLY_ID(1));
					const u16 tint = RGB15(16, 23, 30);
					if (pressed3DSUI == 6) glBoxFilled(214, 2, 232, 18, tint);
					else glBoxFilled(235, 2, 254, 18, tint);
					glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(0));
				}
			}
		} else {
			int spawnedboxXpos = 96;
			int iconXpos = 112;

			int realCurPos = (titleboxXpos[ms().secondaryDevice] + 32) / titleboxXspacing;
			int titleboxOffset = (realCurPos * titleboxXspacing) - (titleboxXpos[ms().secondaryDevice]);

			// One icon bank per box drawn below, or two boxes in the same frame
			// alias onto one bank (see ICON_GRID_BANKS in iconHandler.h).
			static_assert(2 * ICON_GRID_MAX_OFFSET + 1 <= ICON_GRID_BANKS,
					  "icon grid draws more boxes than it has texture banks");
			int maxIconNumber = (ms().theme == TWLSettings::EThemeSaturn ? 0 : ICON_GRID_MAX_OFFSET);
			for (int pos = std::max(CURPOS - maxIconNumber, 0); pos <= std::min(CURPOS + maxIconNumber, 39); pos++) {
				int i = pos;

				// Stop drawing if the rest of the boxes are empty (with hide empty boxes enabled)
				if (ms().hideEmptyBoxes && (i != 0 && i >= spawnedtitleboxes - (movingApp != -1)))
					break;

				if (movingApp == -1) {
					spawnedboxXpos = 96 + pos * titleboxXspacing;
					iconXpos = 112 + pos * titleboxXspacing;

					if (ms().theme == TWLSettings::EThemeDSi) {
						if (titleboxOffset >= 22 && titleboxOffset <= 32 && (i == realCurPos || i == realCurPos - 1)) {
							int adjust = 0;
							if (i == realCurPos)
								adjust = (titleboxOffset - 22) * 7 / 10;
							else if (i == realCurPos - 1)
								adjust = -((10 - (titleboxOffset - 22)) * 7 / 10);

							spawnedboxXpos += adjust;
							iconXpos += adjust;
						} else if (i < realCurPos) {
							spawnedboxXpos -= 7;
							iconXpos -= 7;
						} else if (i > realCurPos) {
							spawnedboxXpos += 7;
							iconXpos += 7;
						}
					}
				} else {
					// Move mode. insertSlotAtScreenX() in fileBrowse.cpp is the inverse
					// of this layout -- keep the two in step.
					spawnedboxXpos = 96 + 38 + pos * titleboxXspacing;
					iconXpos = 112 + 38 + pos * titleboxXspacing;

					if (i >= movingApp - (PAGENUM * (ms().is3DSEnhanced() ? MAX_PAGE_ITEMS : 40)))
						i++;

					// The gap left by the moving app shifts content one slot right,
					// which would widen the entries drawn this frame to
					// [CURPOS-3, CURPOS+4] -- one more than ICON_GRID_BANKS, so two
					// would alias. The extra box sits off the right of the screen
					// (move mode uses titleboxXspacing 76), so drop it instead.
					// continue, not break: the DSi brace below reads the loop's
					// final spawnedboxXpos, which is already assigned above.
					if (i > CURPOS + maxIconNumber)
						continue;
				}

				// Positions are final here (after the DSi nudge and the move-mode
				// shift), so skip boxes that fall entirely off-screen. Saves up to
				// two glSprite/drawIcon pairs per frame and stops drawIcon marking
				// palettes dirty for entries nobody can see. Every sprite drawn at
				// this x (box full/empty, folder, settings) is a fixed 64px wide.
				const int boxScreenX = spawnedboxXpos - titleboxXpos[ms().secondaryDevice];
				if (boxScreenX <= -64 || boxScreenX >= SCREEN_WIDTH)
					continue;

				if (i < spawnedtitleboxes) {
					if (isDirectory[i]) {
						glSprite(spawnedboxXpos - titleboxXpos[ms().secondaryDevice],
								 (titleboxYpos - 3) + titleboxYposDropDown[i % 5],
								 GL_FLIP_NONE, tex().folderImage());
						if (customIcon[i])
							drawIcon(iconXpos - titleboxXpos[ms().secondaryDevice],
									 (titleboxYpos + iconYposOnTitleBox) + titleboxYposDropDown[i % 5],
									 i);
					} else if (!applaunchprep || CURPOS != i) { // Only draw the icon if we're not launching the selcted app
						if (!bnrSysSettings[i]) {
							glSprite(spawnedboxXpos - titleboxXpos[ms().secondaryDevice],
									 titleboxYpos + titleboxYposDropDown[i % 5],
									 GL_FLIP_NONE, &tex().boxfullImage()[0]);
						}
						if (bnrSysSettings[i])
							glSprite(spawnedboxXpos - titleboxXpos[ms().secondaryDevice],
									 (titleboxYpos - 1) + titleboxYposDropDown[i % 5],
									 GL_FLIP_NONE, &tex().settingsImage()[1]);
						else
							drawIcon(iconXpos - titleboxXpos[ms().secondaryDevice],
										(titleboxYpos + iconYposOnTitleBox) + titleboxYposDropDown[i % 5],
										i);
					}
				} else {
					// Empty box
					if (ms().theme > TWLSettings::EThemeDSi) {
						glSprite(spawnedboxXpos - titleboxXpos[ms().secondaryDevice],
								 titleboxYpos + titleboxYposDropDown[i % 5],
								 GL_FLIP_NONE, tex().boxemptyImage());
					} else {
						glSprite(spawnedboxXpos - titleboxXpos[ms().secondaryDevice],
								 titleboxYpos + titleboxYposDropDown[i % 5],
								 GL_FLIP_NONE, &tex().boxfullImage()[1]);
					}
				}
			}

			if (movingApp != -1) {
				// movingAppXpos is the carried box'''s screen x: 96 when it sits on the
				// gap (the keypad move mode never changes it), or wherever the stylus
				// has dragged it to. +16 is the icon'''s inset inside the 64px box, the
				// same 112 - 96 relationship the row above uses.
				const int movingIconXpos = movingAppXpos + 16;
				if (movingAppIsDir) {
					glSprite(movingAppXpos, titleboxYpos - movingAppYpos + titleboxYposDropDown[movingApp % 5],
							 GL_FLIP_NONE, tex().folderImage());
					if (customIcon[MOVING_APP_SLOT])
						drawIcon(movingIconXpos,
								 (titleboxYpos + iconYposOnTitleBox) - movingAppYpos + titleboxYposDropDown[movingApp % 5],
								 -1);
				} else {
					if (!bnrSysSettings[MOVING_APP_SLOT]) {
						glSprite(movingAppXpos,
								 titleboxYpos - movingAppYpos + titleboxYposDropDown[movingApp % 5],
								 GL_FLIP_NONE, &tex().boxfullImage()[0]);
					}
					if (bnrSysSettings[MOVING_APP_SLOT])
						glSprite(movingAppXpos,
								 (titleboxYpos - 1) - movingAppYpos + titleboxYposDropDown[movingApp % 5],
								 GL_FLIP_NONE, &tex().settingsImage()[1]);
					else
						drawIcon(movingIconXpos, (titleboxYpos + iconYposOnTitleBox) - movingAppYpos + titleboxYposDropDown[movingApp % 5], -1);
				}
			}

			if (ms().theme == TWLSettings::EThemeDSi) {
				glSprite(spawnedboxXpos + titleboxXspacing + 20 - titleboxXpos[ms().secondaryDevice], 81, GL_FLIP_H, tex().braceImage());
			}

			if (movingApp != -1 && ms().theme == TWLSettings::EThemeDSi && showMovingArrow) {
				glSprite(115, movingArrowYpos, GL_FLIP_NONE, tex().movingArrowImage());
			}
		} // end else (non-3DS themes)
		}

		// Top icons for stock 3DS theme (3DS Enhanced bakes its 9.0+ top bar into bottom.grf).
		if (ms().theme == TWLSettings::ETheme3DS) {
			int topIconXpos = 116;
			for (int i = 0; i < 3; i++) {
				topIconXpos -= 16;
			}
			if ((isDSiMode() && sdFound()) || bothSDandFlashcard()) {
				//for (int i = 0; i < 2; i++) {
					topIconXpos -= 16;
				//}
				if (ms().secondaryDevice) {
					glSprite(topIconXpos, 1, GL_FLIP_NONE, &tex().smallCartImage()[2]); // SD card
				} else {
					glSprite(topIconXpos, 1, GL_FLIP_NONE,
						 &tex().smallCartImage()[(REG_SCFG_MC == 0x11) ? 1 : 0]); // Slot-1 card
				}
				topIconXpos += 32;
			} else if (ms().gbaBooter == TWLSettings::EGbaNativeGbar2 && (io_dldi_data->ioInterface.features & FEATURE_SLOT_NDS)) {
				// for (int i = 0; i < 2; i++) {
					topIconXpos -= 16;
				//}
				//if (ms().gbaBooter == TWLSettings::EGbaGbar2) {
				//	drawSmallIconGBA(topIconXpos, 1); // GBARunner2
				//} else {
					glSprite(topIconXpos, 1, GL_FLIP_NONE, &tex().smallCartImage()[3]); // GBA Mode
				//}
				topIconXpos += 32;
			}
			if (io_dldi_data->ioInterface.features & FEATURE_SLOT_GBA) {
				topIconXpos -= 16;
				glSprite(topIconXpos, 1, GL_FLIP_NONE,
					 &tex().smallCartImage()[0]); // Slot-1 card
				topIconXpos += 32;
			}
			glSprite(topIconXpos, 1, GL_FLIP_NONE, &tex().smallCartImage()[5]); // Pictochat
			topIconXpos += 32;
			glSprite(topIconXpos, 1, GL_FLIP_NONE, &tex().smallCartImage()[6]); // DS Download Play
			topIconXpos += 32;
			glSprite(topIconXpos, 1, GL_FLIP_NONE, &tex().smallCartImage()[7]); // Internet Browser
			topIconXpos += 32;
			glSprite(topIconXpos, 1, GL_FLIP_NONE, &tex().smallCartImage()[4]); // Manual

			// Replace by baked-in backgrounds on 3DS.

			// glSprite(0, 0, GL_FLIP_NONE, &tex().cornerButtonImage()[0]);
			// if (!sys().isRegularDS())
			// 	glSprite(256 - 44, 0, GL_FLIP_NONE, &tex().cornerButtonImage()[1]);
		}

		if (applaunchprep) {
			if (isDirectory[CURPOS]) {
				glSprite(96, 87 - titleboxYmovepos, GL_FLIP_NONE, tex().folderImage());
				if (customIcon[CURPOS])
					drawIcon(112, 96 - titleboxYmovepos, CURPOS);
			} else {
				if (!bnrSysSettings[CURPOS]) {
					glSprite(96, 84 - titleboxYmovepos, GL_FLIP_NONE, tex().boxfullImage());
				}
				if (bnrSysSettings[CURPOS])
					glSprite(96, 83 - titleboxYmovepos, GL_FLIP_NONE, &tex().settingsImage()[1]);
				else
					drawIcon(112, 96 - titleboxYmovepos, CURPOS);
			}
			// Draw dots after selecting a game/app
			dots().drawAuto();
		}
		if (showSTARTborder && displayGameIcons && (ms().theme < 4 || ms().is3DSEnhanced()) && !folderOpenAnimActive && !zoomModeSwapping) {
			if (ms().is3DSEnhanced()) {
				const Grid3DSLayout &L = grid3DSLayout();
				const int frame = startBorderZoomAnimSeq[startBorderZoomAnimNum] & (tc().startBorderSpriteH() - 1);
				if (zoomAnimActive) {
					const int zE = kZoomEase[std::clamp(zoomAnimFrame, 0, ZOOM_ANIM_FRAMES)];
					const Grid3DSLayout &FL = zoomAnimFromL;
					const int curTS = FL.tileSize + (((L.tileSize - FL.tileSize) * zE) >> 8);
					const int oldX = FL.originX + (CURPOS / FL.rows) * FL.pitchX - zoomAnimFromScrollPx;
					const int oldY = FL.originY + (CURPOS % FL.rows) * FL.pitchY;
					const int newX = L.originX + (CURPOS / L.rows) * L.pitchX - grid3DSScrollPx[ms().secondaryDevice];
					const int newY = L.originY + (CURPOS % L.rows) * L.pitchY;
					const int cx = oldX + (((newX - oldX) * zE) >> 8);
					const int cy = oldY + (((newY - oldY) * zE) >> 8);
					const s32 curScale = (curTS * inttof32(1)) / 40;
					const int halfW = (int)(((s64)32 * curScale) >> 12);
					const int midX = cx + curTS / 2;
					const int offY = (2 * curTS) / 40 + (curTS + 20) / 40;
					if (cx + curTS + 2 > 2 && cx - 3 < 254) {
						glSpriteScale(midX - halfW, cy - offY, curScale, GL_FLIP_NONE, &tex().startbrdImage()[frame]);
						glSpriteScale(midX, cy - offY, curScale, GL_FLIP_H, &tex().startbrdImage()[frame]);
					}
				} else if (L.rows == 3) {
					// Exact sculpted mint cursor collar aligned around 5x3 40x40 tile
					if (cursor3DSDrawX + 42 > 2 && cursor3DSDrawX - 3 < 254) {
						glSprite(cursor3DSDrawX + 20 - 32, cursor3DSDrawY - 5, GL_FLIP_NONE, &tex().startbrdImage()[frame]);
						glSprite(cursor3DSDrawX + 20, cursor3DSDrawY - 5, GL_FLIP_H, &tex().startbrdImage()[frame]);
					}
				} else {
					// Reuse the exact sculpted rounded 3DS mint collar sprite scaled to match the tile size
					const s32 curScale = (L.tileSize * inttof32(1)) / 40;
					const int halfW = (int)(((s64)32 * curScale) >> 12);
					const int midX = cursor3DSDrawX + L.tileSize / 2;
					const int offY = (2 * L.tileSize) / 40 + (L.tileSize + 20) / 40;
					if (cursor3DSDrawX + L.tileSize + 2 > 2 && cursor3DSDrawX - 3 < 254) {
						glSpriteScale(midX - halfW, cursor3DSDrawY - offY, curScale, GL_FLIP_NONE, &tex().startbrdImage()[frame]);
						glSpriteScale(midX, cursor3DSDrawY - offY, curScale, GL_FLIP_H, &tex().startbrdImage()[frame]);
					}
				}

				// Curved left/right side page scroll tabs drawn above the mint cursor (like real 3DS HOME Menu)
				if (tex().arrowTabImage() && dbox_Ypos == -192) {
					const int scrollCol = grid3DSScrollCol[ms().secondaryDevice];
					const int leftShift = (pressed3DSUI == 3 && pressed3DSUITimer > 0) ? -1 : 0;
					const int rightShift = (pressed3DSUI == 4 && pressed3DSUITimer > 0) ? 1 : 0;
					if (scrollCol > 0 || PAGENUM > 0) {
						glSprite(leftShift, 63, GL_FLIP_H, tex().arrowTabImage());
					}
					if (scrollCol < grid3DSMaxScrollCol(last_used_box) || file_count > (PAGENUM + 1) * MAX_PAGE_ITEMS) {
						glSprite(SCREEN_WIDTH - 32 + rightShift, 63, GL_FLIP_NONE, tex().arrowTabImage());
					}
				}
			} else {
				glSprite(96, tc().startBorderRenderY(), GL_FLIP_NONE,
					 &tex().startbrdImage()[startBorderZoomAnimSeq[startBorderZoomAnimNum] &
								(tc().startBorderSpriteH() - 1)]);
				glSprite(96 + tc().startBorderSpriteW(), tc().startBorderRenderY(), GL_FLIP_H,
					 &tex().startbrdImage()[startBorderZoomAnimSeq[startBorderZoomAnimNum] &
								(tc().startBorderSpriteH() - 1)]);
				if (bnrWirelessIcon[CURPOS] > 0)
					glSprite(96, tc().startBorderRenderY(), GL_FLIP_NONE,
						 &tex().wirelessIcons()[(bnrWirelessIcon[CURPOS] - 1) & 31]);
			}

			if (currentBg == 1 && tc().playStopSound() && needToPlayStopSound &&
				waitForNeedToPlayStopSound == 0) {
				snd().playStop();
				waitForNeedToPlayStopSound = 1;
				needToPlayStopSound = false;
			}
		}

		// Refresh the background layer.
		if (currentBg == 1 && !ms().is3DSEnhanced() && ms().theme != TWLSettings::EThemeSaturn && ms().theme != TWLSettings::EThemeHBL)
			drawBubble(tex().bubbleImage());
		if (showSTARTborder && displayGameIcons && ms().theme == TWLSettings::EThemeDSi) {
			glSprite(96, tc().startTextRenderY(), GL_FLIP_NONE, &tex().startImage()[ms().getGameLanguage()]);
		}

		glColor(RGB15(31, 31, 31));
		if (ms().is3DSEnhanced() && selectMenu3DSActive) {
			draw3DSSelectMenu();
		} else if (dbox_Ypos != -192 || (ms().theme == TWLSettings::EThemeSaturn && currentBg == 1) || ms().theme == TWLSettings::EThemeHBL) {
			// Draw the dialog box.
			if (ms().theme != TWLSettings::EThemeSaturn && ms().theme != TWLSettings::EThemeHBL) drawDbox();
			if (ms().is3DSEnhanced() && perGame3DSActive) draw3DSPerGameOverlay();
			if (dbox_showIcon && !isDirectory[CURPOS]) {
				drawIcon(ms().rtl() ? 256 - 56 : 24,
							((ms().theme == TWLSettings::EThemeSaturn || ms().theme == TWLSettings::EThemeHBL) ? 0 : dbox_Ypos) + 24,
							CURPOS);
			}
			if (dbox_selectMenu) {
				int selIconYpos = 96;
				int selIconXpos = ms().rtl() ? 256 - 56 : 32;
				if (ms().kioskMode) {
					if (sdFound()) {
						for (int i = 0; i < 3; i++) {
							selIconYpos -= 14;
						}
					} else {
						for (int i = 0; i < 2; i++) {
							selIconYpos -= 14;
						}
					}
				} else {
					if (sdFound()) {
						for (int i = 0; i < 4; i++) {
							selIconYpos -= 14;
						}
					} else {
						for (int i = 0; i < 3; i++) {
							selIconYpos -= 14;
						}
					}
				}
				if (!sys().isRegularDS()) {
					glSprite(selIconXpos, (ms().theme == TWLSettings::EThemeSaturn ? 0 : dbox_Ypos) + selIconYpos, GL_FLIP_NONE,
						 &tex().cornerButtonImage()[1]); // System Menu
					selIconYpos += 28;
				}
				if (!ms().kioskMode) {
					glSprite(selIconXpos, (ms().theme == TWLSettings::EThemeSaturn ? 0 : dbox_Ypos) + selIconYpos, GL_FLIP_NONE,
						 &tex().cornerButtonImage()[0]); // Settings
					selIconYpos += 28;
				}
				if (sdFound()) {
					if (ms().secondaryDevice) {
						glSprite(selIconXpos, (ms().theme == TWLSettings::EThemeSaturn ? 0 : dbox_Ypos) + selIconYpos, GL_FLIP_NONE,
							 &tex().smallCartImage()[2]); // SD card
					} else {
						glSprite(
							selIconXpos, (ms().theme == TWLSettings::EThemeSaturn ? 0 : dbox_Ypos) + selIconYpos, GL_FLIP_NONE,
							&tex().smallCartImage()[(REG_SCFG_MC == 0x11) ? 1
												  : 0]); // Slot-1 card
					}
					selIconYpos += 28;
				}
				if (io_dldi_data->ioInterface.features & FEATURE_SLOT_GBA) {
					glSprite(
						selIconXpos, (ms().theme == TWLSettings::EThemeSaturn ? 0 : dbox_Ypos) + selIconYpos, GL_FLIP_NONE,
						&tex().smallCartImage()[0]); // Slot-1 card
					selIconYpos += 28;
				} else if (sys().isRegularDS() && ms().gbaBooter != 2) {
				/*	drawSmallIconGBA(selIconXpos, (ms().theme == TWLSettings::EThemeSaturn ? 0 : dbox_Ypos) + selIconYpos); // GBARunner2
				} else {*/
					glSprite(selIconXpos, (ms().theme == TWLSettings::EThemeSaturn ? 0 : dbox_Ypos) + selIconYpos, GL_FLIP_NONE,
						 &tex().smallCartImage()[3]); // GBA Mode
					selIconYpos += 28;
				}
				glSprite(selIconXpos, (ms().theme == TWLSettings::EThemeSaturn ? 0 : dbox_Ypos) + selIconYpos, GL_FLIP_NONE,
					 tex().manualImage()); // Manual
			}
		}

		// Show button_arrowPals (debug feature)
		/*for (int i = 0; i < 16; i++) {
				for (int i2 = 0; i2 < 16; i2++) {
					glBox(i2,i,i2,i,button_arrowPals[(i*16)+i2]);
				}
			}*/
		if (whiteScreen) {
			u16 fillColor = tc().darkLoading() ? RGB15(0, 0, 0) : RGB15(31, 31, 31);
			if (colorTable) fillColor = colorTable[fillColor % 0x8000];
			glBoxFilled(0, 0, 256, 192, fillColor);
		}
		if (showProgressIcon && ms().theme != TWLSettings::EThemeSaturn) {
			glSprite(ms().rtl() ? 16 : 224, 152, GL_FLIP_NONE, &tex().progressImage()[progressAnimNum]);
		}
		if (showProgressBar) {
			if (progressBarLength > 192) progressBarLength = 192;
			int barXpos = ms().rtl() ? 256 - 19 : 19;
			int barYpos = 157;
			if (ms().theme == TWLSettings::EThemeSaturn) {
				barXpos += ms().rtl() ? -12 : 12;
				barYpos += 12;
			}
			extern int getFavoriteColor(void);
			u16 fillColor = tc().progressBarUserPalette() ? progressBarColors[getFavoriteColor()] : tc().progressBarColor();
			u16 fillColorBack = tc().darkLoading() ? RGB15(6, 6, 6) : RGB15(23, 23, 23);
			if (colorTable) {
				fillColor = colorTable[fillColor % 0x8000];
				fillColorBack = colorTable[fillColorBack % 0x8000];
			}
			if (ms().rtl()) {
				glBoxFilled(barXpos, barYpos, barXpos-192, barYpos+5, fillColorBack);
				if (progressBarLength > 0) {
					glBoxFilled(barXpos, barYpos, barXpos-progressBarLength, barYpos+5, fillColor);
				}
			} else {
				glBoxFilled(barXpos, barYpos, barXpos+192, barYpos+5, fillColorBack);
				if (progressBarLength > 0) {
					glBoxFilled(barXpos, barYpos, barXpos+progressBarLength, barYpos+5, fillColor);
				}
			}
		}

		if (ms().is3DSEnhanced() && homeSettingsSheetActive)
			drawHomeSettingsSheet();

		//}
		glEnd2D();
		GFX_FLUSH = 0;
		updateFrame = false;
		if (swapGpuFence3DS > 0) {
			swapGpuFence3DS = swapGpuFence3DS - 1;
		}
	} else if (swapGpuFence3DS > 0) {
		swapGpuFence3DS = swapGpuFence3DS - 1;
	}

	if (boxArtColorDeband) {
		//ndmaCopyWordsAsynch(0, tex().frameBuffer(secondBuffer), BG_GFX, 0x18000);
		dmaCopyHalfWordsAsynch(1, tex().frameBufferBot(secondBuffer), BG_GFX_SUB, 0x18000);
		secondBuffer = !secondBuffer;
	}

	bottomBgRefresh(); // Refresh the background image on vblank
}

bool allowNewPhotoLoad = true;
static bool currentPhotoIsBootstrap = false;
static std::string currentPhotoPath;
static int currentBootstrapPhoto = 0;

void loadPhoto(const std::string &path);
void loadBootstrapScreenshot(FILE *file);

bool loadPhotoList() {
	if (!allowNewPhotoLoad) {
		return false;
	}

	DIR *dir;
	struct dirent *ent;
	std::string photoDir;
	std::string dirPath = sys().isRunFromSD() ? "sd:/_nds/TWiLightMenu/dsimenu/photos/" : "fat:/_nds/TWiLightMenu/dsimenu/photos/";
	std::vector<std::string> photoList;

	if ((dir = opendir(dirPath.c_str())) == NULL) {
		dirPath = sys().isRunFromSD() ? "fat:/_nds/TWiLightMenu/dsimenu/photos/" : "sd:/_nds/TWiLightMenu/dsimenu/photos/";
		dir = opendir(dirPath.c_str());
	}

	if (dir) {
		/* print all the files and directories within directory */
		while ((ent = readdir(dir)) != NULL) {
			photoDir = ent->d_name;
			if (photoDir == ".." || photoDir == "..." || photoDir == "." || photoDir.substr(0, 2) == "._" ||
				photoDir.substr(photoDir.find_last_of(".") + 1) != "png")
				continue;

			// Reallocation here, but prevents our vector from being filled with garbage
			photoList.emplace_back(dirPath + photoDir);
		}
		closedir(dir);
		if (photoList.size() > 0) {
			currentPhotoPath = photoList[rand() / ((RAND_MAX + 1u) / photoList.size())];
			loadPhoto(currentPhotoPath);
			currentPhotoIsBootstrap = false;
			return true;
		}
	}

	// If no photos found, try find a bootstrap screenshot
	FILE *file = fopen(sys().isRunFromSD() ? "sd:/_nds/nds-bootstrap/screenshots.tar" : "fat:/_nds/nds-bootstrap/screenshots.tar", "rb");
	if (!file)
		file = fopen(sys().isRunFromSD() ? "fat:/_nds/nds-bootstrap/screenshots.tar" : "sd:/_nds/nds-bootstrap/screenshots.tar", "rb");
	
	if (file) {
		std::vector<int> screenshots;
		fseek(file, 0x200, SEEK_SET);
		for (int i = 0; i < 50; i++) {
			if (fgetc(file) == 'B')
				screenshots.push_back(i);
			fseek(file, 0x18400 - 1, SEEK_CUR);
		}

		if (screenshots.size() > 0) {
			currentBootstrapPhoto = screenshots[rand() % screenshots.size()];
			fseek(file, 0x200 + 0x18400 * currentBootstrapPhoto, SEEK_SET);
			loadBootstrapScreenshot(file);
			currentPhotoIsBootstrap = true;
			return true;
		}
	}

	// If no photos or screenshots found, then draw the default
	char path[64];
	snprintf(path, sizeof(path), "nitro:/languages/%s/photo_default.png", ms().getGuiLanguageString().c_str());
	currentPhotoPath = path;
	loadPhoto(path);
	currentPhotoIsBootstrap = false;
	return true;
}

void loadPhoto(const std::string &path) {
	std::vector<unsigned char> image;
	bool alternatePixel = false;
	bool alternatePixel2 = false;

	lodepng::decode(image, photoWidth, photoHeight, path);

	if (photoWidth > 208 || photoHeight > 156) {
		image.clear();
		// Image is too big, load the default
		char path[64];
		snprintf(path, sizeof(path), "nitro:/languages/%s/photo_default.png", ms().getGuiLanguageString().c_str());
		currentPhotoPath = path;
		lodepng::decode(image, photoWidth, photoHeight, path);
	}

	u16* topBorderBuffer = tex().topBorderBuffer();
	u16* topBorderBuffer2 = tex().topBorderBuffer2();
	u16 *bgSubBuffer = tex().beginBgSubModify();
	u16* bgSubBuffer2 = tex().bgSubBuffer2();

	tex().clearTopGuiMask(24, 24, 208, 156); // The photo covers any GUI there
	// Fill area with black
	for (int y = 24; y < 180; y++) {
		dmaFillHalfWords(0x8000, topBorderBuffer + (y * 256) + 24, 208 * 2);
		dmaFillHalfWords(0x8000, bgSubBuffer + (y * 256) + 24, 208 * 2);
		if (boxArtColorDeband) {
			dmaFillHalfWords(0x8000, topBorderBuffer2 + (y * 256) + 24, 208 * 2);
			dmaFillHalfWords(0x8000, bgSubBuffer2 + (y * 256) + 24, 208 * 2);
		}
	}

	// Start loading
	uint startX = 24 + (208 - photoWidth) / 2;
	for (int b = 0; b < boxArtColorDeband+1; b++) {
		uint y = 24 + ((156 - photoHeight) / 2);
		uint x = startX;
		for (uint i=0;i<image.size()/4;i++) {
			if (x >= startX + photoWidth) {
				x = startX;
				y++;
			}

			const u8 oldR = image[(i*4)];
			const u8 oldG = image[(i*4)+1];
			const u8 oldB = image[(i*4)+2];
			const u8 oldAlpha = image[(i*4)+3];
			u8 newR = oldR;
			u8 newG = oldG;
			u8 newB = oldB;
			u8 newAlpha = oldAlpha;
			if (alternatePixel) {
				if (oldR >= 4 && oldR < 0xFC) newR += 4;
				if (oldG >= 4 && oldG < 0xFC) newG += 4;
				if (oldB >= 4 && oldB < 0xFC) newB += 4;
				if (oldAlpha >= 4 && oldAlpha < 0xFC) newAlpha += 4;
			}
			if (alternatePixel2 && boxArtColorDeband) {
				if (oldR >= 2 && newR < 0xFE) newR += 2;
				if (oldG >= 2 && newG < 0xFE) newG += 2;
				if (oldB >= 2 && newB < 0xFE) newB += 2;
				if (oldAlpha >= 2 && newAlpha < 0xFE) newAlpha += 2;
			}
			const u16 color = newR>>3 | (newG>>3)<<5 | (newB>>3)<<10 | BIT(15);
			if (b == 0) {
				u16* dst = topBorderBuffer+(y * 256 + x);
				if (oldAlpha == 255) {
					*dst = color;
				} else {
					*dst = alphablend(color, 0, newAlpha);
				}
				if (colorTable) {
					*dst = colorTable[*dst % 0x8000] | BIT(15);
				}
				bgSubBuffer[y * 256 + x] = *dst;
			} else if (boxArtColorDeband) {
				u16* dst = topBorderBuffer2+(y * 256 + x);
				if (oldAlpha == 255) {
					*dst = color;
				} else {
					*dst = alphablend(color, 0, newAlpha);
				}
				if (colorTable) {
					*dst = colorTable[*dst % 0x8000] | BIT(15);
				}
				bgSubBuffer2[y * 256 + x] = *dst;
			}
			if ((i % photoWidth) == photoWidth-1) {
				alternatePixel = !alternatePixel;
				alternatePixel2 = !alternatePixel2;
			}
			alternatePixel = !alternatePixel;
			alternatePixel2 = !alternatePixel2;
			x++;
		}
		alternatePixel = !alternatePixel;
	}

	tex().commitBgSubModify();
}

void loadBootstrapScreenshot(FILE *file) {
	// Simple check to ensure we're seeked to a BMP
	if (fgetc(file) != 'B' || fgetc(file) != 'M')
		return;

	photoWidth = 208;
	photoHeight = 156;

	// All nds-bootstrap screenshots should be this size, if it's not something's wrong
	u32 bmpSize;
	fread(&bmpSize, 4, 1, file);
	if (bmpSize != 0x18046)
		return;

	fseek(file, 0x40, SEEK_CUR);
	u16 *buffer = new u16[256 * 192];
	fread(buffer, 2, 256 * 192, file);

	u16* topBorderBuffer = tex().topBorderBuffer();
	u16* topBorderBuffer2 = tex().topBorderBuffer2();
	u16 *bgSubBuffer = tex().beginBgSubModify();
	u16* bgSubBuffer2 = tex().bgSubBuffer2();

	tex().clearTopGuiMask(24, 24, 208, 156); // The photo covers any GUI there
	// Fill area with black
	for (int y = 24; y < 180; y++) {
		dmaFillHalfWords(0x8000, topBorderBuffer + (y * 256) + 24, 208 * 2);
		dmaFillHalfWords(0x8000, bgSubBuffer + (y * 256) + 24, 208 * 2);
		if (boxArtColorDeband) {
			dmaFillHalfWords(0x8000, topBorderBuffer2 + (y * 256) + 24, 208 * 2);
			dmaFillHalfWords(0x8000, bgSubBuffer2 + (y * 256) + 24, 208 * 2);
		}
	}

	// Start loading
	for (uint row = 0; row < photoHeight; row++) {
		for (uint col = 0; col < photoWidth; col++) {
			u16 val = buffer[(row * 12 / 10) * 256 + (col * 12 / 10)];

			// RGB 565 -> BGR 5551
			val = ((val >> 11) & 0x1F) | ((val & (0x1F << 6)) >> 1) | ((val & 0x1F) << 10) | BIT(15);
			/* if (colorTable) {
				val = colorTable[val % 0x8000] | BIT(15); // TODO: Remove this when nds-bootstrap supports color modes
			} */

			u8 y = photoHeight - row - 1;
			topBorderBuffer[(24 + y) * 256 + 24 + col] = val;
			bgSubBuffer[(24 + y) * 256 + 24 + col] = val;
			if (boxArtColorDeband) {
				topBorderBuffer2[(24 + y) * 256 + 24 + col] = val;
				bgSubBuffer2[(24 + y) * 256 + 24 + col] = val;
			}
		}
	}
	tex().commitBgSubModify();

	delete[] buffer;
}

static std::string loadedDate;

ITCM_CODE void drawCurrentDate() {
	// Load date
	std::string currentDate = getDate();
	if (currentDate == loadedDate && !reloadDate)
		return;

	loadedDate = currentDate;

	ms().macroMode ? tex().drawDateTimeMacro(loadedDate.c_str(), tc().dateRenderX(), tc().dateRenderY(), true) : tex().drawDateTime(loadedDate.c_str(), tc().dateRenderX(), tc().dateRenderY(), true);

	reloadDate = false;
}

static std::string loadedTime;

ITCM_CODE void drawCurrentTime() {
	// Load time
	std::string currentTime = retTime();
	if (currentTime[0] == ' ')
		currentTime[0] = '0';
	currentTime[2] = showColon ? ':' : ' ';

	if (currentTime == loadedTime && !reloadTime)
		return;

	loadedTime = currentTime;

	ms().macroMode ? tex().drawDateTimeMacro(currentTime.c_str(), tc().timeRenderX(), tc().timeRenderY(), false) : tex().drawDateTime(currentTime.c_str(), tc().timeRenderX(), tc().timeRenderY(), false);

	reloadTime = false;
}

void clearBoxArt() {
	if (ms().macroMode) return;
	tex().drawOverBoxArt(photoWidth, photoHeight);

	extern uint boxArtWidth, boxArtHeight;
	boxArtWidth = boxArtHeight = 0;
}

// static char videoFrameFilename[256];

void graphicsInit() {
	logPrint("graphicsInit()\n");

	// for (int i = 0; i < 12; i++) {
	// 	launchDotFrame[i] = 5;
	// }

	if (ms().theme == TWLSettings::EThemeDSi) {
		titleboxXspeed = 8;
		iconYposOnTitleBox = 13;
	}

	for (int i = 0; i < 5; i++) {
		dropBounce[i] = 0;
		dropSpeed[i] = initialDropSpeed;

		if (ms().is3DSTheme() || ms().theme == TWLSettings::EThemeSaturn || ms().theme == TWLSettings::EThemeHBL) {
			dropDownY[i] = 0.0f;
			titleboxYposDropDown[i] = 0;
		} else {
			dropDownY[i] = -85.0f - 80.0f;
			titleboxYposDropDown[i] = dropDownY[i];
		}
	}
	int dropDownType = rand() % 4;
	switch (dropDownType) {
		// Left to Right
		case 0:
			for (int i = 0; i < 5; i++) dropDelay[i] = 6 + i * 4;
			break;

		// Right to Left
		case 1:
			for (int i = 0; i < 5; i++) dropDelay[i] = 6 + (4-i) * 4;
			break;

		// V-Shape (\/)
		case 2:
			dropDelay[2] = 8;
			for (int i = 1; i <= 2; i++) {
				dropDelay[2+i] = 8+(i*3);
				dropDelay[2-i] = 8+(i*3);
			}
			break;

		// Inverted V-Shape (/\)
		case 3:
		default:
			dropDelay[2] = 14;
			for (int i = 1; i <= 2; i++) {
				dropDelay[2+i] = 14-(i*3);
				dropDelay[2-i] = 14-(i*3);
			}
			break;
	}
	dropDown = false;

	titleboxXpos[0] = ms().cursorPosition[0] * titleboxXspacing;
	titleboxXdest[0] = ms().cursorPosition[0] * titleboxXspacing;
	titlewindowXpos[0] = ms().cursorPosition[0] * 5;
	titlewindowXdest[0] = ms().cursorPosition[0] * 5;
	titleboxXpos[1] = ms().cursorPosition[1] * titleboxXspacing;
	titleboxXdest[1] = ms().cursorPosition[1] * titleboxXspacing;
	titlewindowXpos[1] = ms().cursorPosition[1] * 5;
	titlewindowXdest[1] = ms().cursorPosition[1] * 5;

	SetBrightness(0, (ms().theme == TWLSettings::EThemeSaturn || ms().theme == TWLSettings::EThemeHBL) ? -31 : 31);
	SetBrightness(1, (ms().theme == TWLSettings::EThemeSaturn || ms().theme == TWLSettings::EThemeHBL) && !ms().macroMode ? -31 : 31);

	// videoSetup() Called here before.
	// REG_BLDCNT = BLEND_SRC_BG3 | BLEND_FADE_BLACK;

	// swiWaitForVBlank();
	titleboxYpos = tc().titleboxRenderY();
	bubbleYpos = tc().bubbleTipRenderY();
	bubbleXpos = tc().bubbleTipRenderX();

	if (ms().is3DSTheme()) {
		//tex().load3DSTheme();
		rocketVideo_videoYpos = tc().rotatingCubesRenderY();
	}

	if (!ms().macroMode) {
		tex().drawTopBg();
	}
	bottomBgLoad(false, true);
	// consoleDemoInit();

	if (ms().theme != TWLSettings::EThemeSaturn && ms().theme != TWLSettings::EThemeHBL) {
		tex().drawProfileName();
	}

	drawCurrentDate();
	drawCurrentTime();

	// printf("drawn bgload");
	// while (1) {}
	if (!ms().macroMode && ms().showPhoto && tc().renderPhoto()) {
		srand(time(NULL));
		loadPhotoList();
	}

	if (ms().theme == TWLSettings::EThemeHBL) {
		u16* newPalette = (u16*)bubblesPal;
		if (colorTable) {
			for (int i2 = 0; i2 < 6; i2++) {
				*(newPalette+i2) = colorTable[*(newPalette+i2) % 0x8000];
			}
		}

		// Load the texture here.
		hblBubblesID = glLoadTileSet(hblBubbles,   // pointer to glImage array
					   16,	       // sprite width
					   16,	       // sprite height
					   32,	       // bitmap width
					   64,	       // bitmap height
					   GL_RGB16,	   // texture type for glTexImage2D() in videoGL.h
					   TEXTURE_SIZE_32, // sizeX for glTexImage2D() in videoGL.h
					   TEXTURE_SIZE_64, // sizeY for glTexImage2D() in videoGL.h
					   TEXGEN_OFF | GL_TEXTURE_COLOR0_TRANSPARENT, // param for glTexImage2D() in videoGL.h
					   6,	    // Length of the palette to use (6 colors)
					   (u16 *)newPalette, // Load our 16 color tiles palette
					   (u8 *)bubblesBitmap   // image data generated by GRIT
		);
	}

	tex().drawVolumeImageCached();
	tex().drawBatteryImageCached();
	irqSet(IRQ_VBLANK, vBlankHandler);
	irqEnable(IRQ_VBLANK);
	irqSet(IRQ_VCOUNT, frameRateHandler);
	irqEnable(IRQ_VCOUNT);
	// consoleDemoInit();

}
