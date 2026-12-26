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
#pragma once
#define REFRESH_EVERY_VBLANKS 60

#include <nds.h>

bool screenFadedIn(void);
bool screenFadedOut(void);
void SetBrightness(u8 screen, s8 bright);

void drawCurrentDate();
void drawCurrentTime();

bool loadPhotoList();
void reloadPhoto();
void clearBoxArt();

// Resume the 3DS theme's background video after the band has been covered.
void resumeRotatingCubesVideo();
void graphicsInit();
extern u16* colorTable;

// 3DS 1..4-row zoomable grid layout & horizontal scroll state (per device: 0=SD, 1=Flashcard)
struct Grid3DSLayout {
	int rows;
	int cols;
	int pitchX;
	int pitchY;
	int originX;
	int originY;
	int tileSize;
	int iconSize;
	int iconOff;
};
extern int grid3DSRows; // 1..4 (default 3 = authentic 5x3)
const Grid3DSLayout &grid3DSLayout();
extern bool zoomAnimActive;
extern bool zoomModeSwapping;
extern int zoomAnimFrame;
extern Grid3DSLayout zoomAnimFromL;
extern int zoomAnimFromScrollCol;
extern int zoomAnimFromScrollPx;
extern int grid3DSScrollCol[2];
extern int grid3DSScrollPx[2];
extern volatile int pendingScrollCol3DS;
extern volatile int swapOverrideSide3DS; // 0=normal, 1=col 0 uses PEEK_LEFT, -1=col cols-1 uses PEEK_RIGHT
extern volatile int swapGpuFence3DS;     // decremented after GFX_FLUSH; 0 guarantees previous list is retired
extern volatile int swapEaseTargetCol3DS;// -1=use grid3DSScrollCol; >=0=ease target during 5-step park-in-peek swap
extern volatile int swapActiveDir3DS;    // 0=none, 1=stepping right (pre-commit), -1=stepping left (pre-commit)
extern bool grid3DSScrollDrag;
extern bool cursor3DSSnap;
extern int pressed3DSUI;      // 0=none, 1=Manual, 2=Open, 3=LeftArrow, 4=RightArrow, 5=Tile, 6=ZoomIn, 7=ZoomOut
extern int pressed3DSUITimer; // frames remaining
extern bool folderOpenAnimActive;
extern int folderOpenAnimFrame;
extern int folderOpenAnimX;
extern int folderOpenAnimY;
extern bool homeSettingsSheetActive;
extern bool homeSettingsSheetRedraw;
extern int homeSettingsFocus;
extern int homeSettingsBrightness;
extern bool homeSettingsSfxEnabled;
extern bool selectMenu3DSActive;
extern int selectMenu3DSFocus;
extern int selectMenu3DSCount;
extern int selectMenu3DSOps[4];
extern bool selectMenu3DSDisabled[4];
extern bool perGame3DSActive;
extern int perGame3DSTotal;
extern int perGame3DSFirst;
extern int perGame3DSFocus;
extern int perGame3DSVisible;
extern bool perGame3DSIsAction[3];
void grid3DSEnsureVisible(int curPos, int lastUsedBox);
int grid3DSMaxScrollCol(int lastUsedBox);

template<typename T> inline const T abs(T const & x)
{
	return ( x < 0) ? -x : x;
}