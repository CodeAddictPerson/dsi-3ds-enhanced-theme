#include "iconHandler.h"
#include "ThemeTextures.h"
#include "common/twlmenusettings.h"
#include "common/logging.h"
#include <gl2d.h>
#include <ctype.h>
#include <nds.h>
#include <stdio.h>
#include <sys/stat.h>

bool initialized;
int activeIconGridBanks = 2 * ICON_GRID_MAX_OFFSET + 1;

static int _iconTexID[NDS_ICON_BANK_COUNT];
static u16 _paletteCache[NDS_ICON_BANK_COUNT][16];

glImage _ndsIcon[NDS_ICON_BANK_COUNT][TWL_ICON_FRAMES];

static int _peekTexID[ICON_PEEK_BANKS];
static u16 _peekPaletteCache[ICON_PEEK_BANKS][16];
static glImage _peekIcon[ICON_PEEK_BANKS][1];
static bool peekInitialized = false;

static int _zoomTexID[ICON_ZOOM_BANKS];
static u16 _zoomPaletteCache[ICON_ZOOM_BANKS][16];
static glImage _zoomIcon[ICON_ZOOM_BANKS][1];
static bool zoomInitialized = false;
static bool zoomModeDirect40 = false;
bool zoomBanksReady = false;

static u8 clearTiles[(32 * 256) / 2] = {0};
static u16 blackPalette[16 * 8] = {0};

// Set if any bank's texture allocation ever failed; see glLoadTileSetIntoSlot.
static bool iconBankAllocFailed = false;

/**
 * Gets the current icon stored at the specified index.
 * If the index is out of bounds or the icon manager is not
 * initialized, returns null.
 */
const glImage *getIcon(int num) {
	if (BAD_ICON_IDX(num) || !initialized)
		return NULL;
	return _ndsIcon[num];
}

const glImage *getPeekIcon(int peekIdx) {
	if (peekIdx < 0 || peekIdx >= ICON_PEEK_BANKS || !peekInitialized)
		return NULL;
	return _peekIcon[peekIdx];
}

void glLoadPeekIcon(int peekIdx, const u16 *_palette, const u8 *_tiles) {
	if (peekIdx < 0 || peekIdx >= ICON_PEEK_BANKS)
		return;
	swiCopy(_palette, _peekPaletteCache[peekIdx], 4 * sizeof(u16) | COPY_MODE_COPY | COPY_MODE_WORD);
	const int textureID = _peekTexID[peekIdx];
	glBindTexture(0, textureID);
	if (!glTexImage2D(0, 0, GL_RGB16, TEXTURE_SIZE_32, TEXTURE_SIZE_32, 0,
			TEXGEN_OFF | GL_TEXTURE_COLOR0_TRANSPARENT, _tiles)) {
		iconBankAllocFailed = true;
		nocashMessage("glTexImage2D failed for peek icon bank!");
	}
	glColorTableEXT(0, 0, 16, 0, 0, _palette);
	_peekIcon[peekIdx][0].width = 32;
	_peekIcon[peekIdx][0].height = 32;
	_peekIcon[peekIdx][0].u_off = 0;
	_peekIcon[peekIdx][0].v_off = 0;
	_peekIcon[peekIdx][0].textureID = textureID;
}

const glImage *getZoomIcon(int zoomIdx) {
	if (zoomIdx < 0 || zoomIdx >= ICON_ZOOM_BANKS || !zoomInitialized)
		return NULL;
	return _zoomIcon[zoomIdx];
}

void glLoadZoomIcon(int zoomIdx, const u16 *_palette, const u8 *_tiles) {
	if (zoomIdx < 0 || zoomIdx >= ICON_ZOOM_BANKS)
		return;
	swiCopy(_palette, _zoomPaletteCache[zoomIdx], 4 * sizeof(u16) | COPY_MODE_COPY | COPY_MODE_WORD);
	const int textureID = _zoomTexID[zoomIdx];
	glBindTexture(0, textureID);
	if (!glTexImage2D(0, 0, GL_RGB16, TEXTURE_SIZE_32, TEXTURE_SIZE_32, 0,
			TEXGEN_OFF | GL_TEXTURE_COLOR0_TRANSPARENT, _tiles)) {
		zoomBanksReady = false;
		nocashMessage("glTexImage2D failed for zoom icon bank!");
	}
	glColorTableEXT(0, 0, 16, 0, 0, _palette);
	_zoomIcon[zoomIdx][0].width = 32;
	_zoomIcon[zoomIdx][0].height = 32;
	_zoomIcon[zoomIdx][0].u_off = 0;
	_zoomIcon[zoomIdx][0].v_off = 0;
	_zoomIcon[zoomIdx][0].textureID = textureID;
}

/**
 * Copied glLoadTileSet directly from gl2d.c
 *
 * With the added feature of specifitying the preallocated textureID.
 * The texture ID is intended to have already been initialized, as well
 * as palette already set.
 *
 * Do not call this directly, instead, use only loadIcon.
 */
void glLoadTileSetIntoSlot(int num, int tile_wid, int tile_hei, int bmp_wid, int bmp_hei, GL_TEXTURE_TYPE_ENUM type,
			   int sizeX, int sizeY, int param, int pallette_width, const u16 *_palette,
			   const uint8 *_texture, bool init) {
	int textureID;
	glImage *sprite;

	switch (num) {
	default:
		if (BAD_ICON_IDX(num))
			return;
		textureID = _iconTexID[num];
		sprite = _ndsIcon[num];
		break;
	}

	glBindTexture(0, textureID);
	// Icon banks are allocated after the theme's textures (main.cpp), so they are
	// the first thing to fail if a heavy custom theme exhausts texture VRAM. On
	// failure the UV coords below are still written against a stale textureID and
	// the icon draws as garbage, so record it rather than fail silently.
	// Only nocashMessage here, never logPrint: this runs inside the vblank IRQ via
	// execDeferredIconUpdates(), and logPrint does fopen/fwrite on the SD card.
	// iconManagerInit() reports the flag from the main thread instead.
	if (!glTexImage2D(0, 0, type, sizeX, sizeY, 0, param, _texture)) {
		iconBankAllocFailed = true;
		nocashMessage("glTexImage2D failed for icon bank!");
	}
	glColorTableEXT(0, 0, pallette_width, 0, 0, _palette);

	int i = 0;
	int x, y;

	// init sprites texture coords and texture ID
	for (y = 0; y < (bmp_hei / tile_hei); y++) {
		for (x = 0; x < (bmp_wid / tile_wid); x++) {
			sprite[i].width = tile_wid;
			sprite[i].height = tile_hei;
			sprite[i].u_off = x * tile_wid;
			sprite[i].v_off = y * tile_hei;
			sprite[i].textureID = textureID;
			i++;
		}
	}
}

static inline GL_TEXTURE_SIZE_ENUM tex_height(int texHeight) {
	switch (texHeight) {
	case 8:
		return TEXTURE_SIZE_8;
	case 16:
		return TEXTURE_SIZE_16;
	case 32:
		return TEXTURE_SIZE_32;
	case 64:
		return TEXTURE_SIZE_64;
	case 128:
		return TEXTURE_SIZE_128;
	case 256:
		return TEXTURE_SIZE_256;
	case 512:
		return TEXTURE_SIZE_512;
	case 1024:
		return TEXTURE_SIZE_1024;
	default:
		return TEXTURE_SIZE_8;
	}
}

/**
 * Initializes an icon into one of the NDS_ICON_BANK_COUNT existing banks,
 * overwritting the previous data.
 * num must be in the range [0, NDS_ICON_BANK_COUNT - 1], OR ONE OF
 * GBA_ICON, GBC_ICON, or NES_ICON
 *
 * If init is true, then the palettes will be copied into
 * texture memory before being bound with
 * glColorTableEXT.
 *
 * Otherwise, they will be replacing the existing palette
 * using glColorTableSubEXT at the same memory location.
 */
void glLoadIcon(int num, const u16 *_palette, const u8 *_tiles, int texHeight, bool init) {
	if (!BAD_ICON_IDX(num))
		swiCopy(_palette, _paletteCache[num], 4 * sizeof(u16) | COPY_MODE_COPY | COPY_MODE_WORD);

	glLoadTileSetIntoSlot(num,
			      32,		     // sprite width
			      32,		     // sprite height
			      32,		     // bitmap image width
			      texHeight,	     // bitmap image height
			      GL_RGB16,		     // texture type for glTexImage2D() in videoGL.h
			      TEXTURE_SIZE_32,       // sizeX for glTexImage2D() in videoGL.h
			      tex_height(texHeight), // sizeY for glTexImage2D() in videoGL.h
			      TEXGEN_OFF | GL_TEXTURE_COLOR0_TRANSPARENT,
			      16,		 // Length of the palette to use (16 colors)
			      (u16 *)_palette, // Image palette
			      (u8 *)_tiles,      // Raw image data
			      init);
}

void glLoadPalette(int num, const u16 *_palette) {
	if (!BAD_ICON_IDX(num))
		swiCopy(_palette, _paletteCache[num], 4 * sizeof(u16) | COPY_MODE_COPY | COPY_MODE_WORD);

	glReloadIconPalette(num);
}

/**
 * Reloads the palette in the given slot from
 * the palette cache.
 */
void glReloadIconPalette(int num) {

	int textureID;
	const u16 *cachedPalette;
	switch (num) {
	default:
		if (BAD_ICON_IDX(num))
			return;
		textureID = _iconTexID[num];
		cachedPalette = _paletteCache[num];
		break;
	}
	
	glBindTexture(0, textureID);
	glColorTableEXT(0, 0, 16, 0, 0, cachedPalette);
}

/**
 * Reloads all the palettes in the palette cache if
 * they have been corrupted.
 */
void reloadIconPalettes() {
	// Spread repairs safely across blanking intervals so VRAM_E never stays
	// unmapped into active display scanlines (causes black flicker on 4-row zoom).
	static int cursor = 0;
	const int totalMain = activeIconGridBanks;
	const int totalPeek = peekInitialized ? ICON_PEEK_BANKS : 0;
	const int totalZoom = zoomInitialized ? ICON_ZOOM_BANKS : 0;
	const int total = totalMain + 1 + totalPeek + totalZoom;
	if (total <= 0)
		return;
	if (cursor >= total)
		cursor = 0;

	int processed = 0;
	while (processed < total && processed < 10) {
		if (!vramSafeToUnmap())
			return;
		const int idx = cursor;
		if (idx < totalMain) {
			glReloadIconPalette(idx);
		} else if (idx == totalMain) {
			glReloadIconPalette(ICON_MOVING_BANK);
		} else if (idx < totalMain + 1 + totalPeek) {
			const int p = idx - (totalMain + 1);
			glBindTexture(0, _peekTexID[p]);
			glColorTableEXT(0, 0, 16, 0, 0, _peekPaletteCache[p]);
		} else {
			const int z = idx - (totalMain + 1 + totalPeek);
			glBindTexture(0, _zoomTexID[z]);
			glColorTableEXT(0, 0, 16, 0, 0, _zoomPaletteCache[z]);
		}
		cursor = (cursor + 1) % total;
		processed++;
	}
}
/**
 * Loads an icon into one of the NDS_ICON_BANK_COUNT existing banks,
 * overwritting the previous data.
 * num must be in the range [0, NDS_ICON_BANK_COUNT - 1], or else this
 * function does nothing.
 *
 * If init is true, then the palettes will be copied into
 * texture memory before being bound with
 * glColorTableEXT.
 *
 * Otherwise, they will be replacing the existing palette
 * using glColorTableSubEXT at the same memory location.
 */
void glLoadIcon(int num, const u16 *palette, const u8 *tiles, int texHeight) {
	glLoadIcon(num, palette, tiles, texHeight, false);
}

/**
 * Clears an icon from the bank.
 */
void glClearIcon(int num) { glLoadIcon(num, blackPalette, clearTiles, 256, true); }

/**
 * Allocates and initializes the VRAM locations for
 * icons. Must be called before the icon manager is used.
 */
void iconManagerInit() {
	logPrint("iconManagerInit()\n");

	activeIconGridBanks = ms().is3DSEnhanced() ? GRID3DS_VISIBLE : (2 * ICON_GRID_MAX_OFFSET + 1);

	tex().loadIconUnknownTexture();

	// Allocate texture memory for the icon banks.
	glGenTextures(NDS_ICON_BANK_COUNT, _iconTexID);

	// Initialize empty data only for the active banks (+ dedicated moving bank)
	// so Bank A keeps full headroom on non-3DS themes.
	// For 3DS Enhanced, initialize all 60 permanent static 32x32 banks (30 KB)
	// plus 1 dedicated 32x256 animated bank (4 KB) for the selected/moving icon:
	// ~90 / 128 KB Bank A VRAM (~38 KB headroom), 60 FPS scrolling across all
	// 60 page items at every zoom level (1..4 rows) with zero swaps or glitches.
	for (int i = 0; i < NDS_ICON_BANK_COUNT; i++) {
		if (i >= activeIconGridBanks && i != ICON_MOVING_BANK)
			continue;
		const int initTexH = (ms().is3DSEnhanced() && i != ICON_MOVING_BANK) ? 32 : TWL_TEX_HEIGHT;
		glLoadIcon(i, tex().iconUnknownTexture()->palette(), tex().iconUnknownTexture()->bytes(),
			   initTexH, true);
	}

	if (ms().is3DSEnhanced()) {
		glGenTextures(ICON_PEEK_BANKS, _peekTexID);
		for (int i = 0; i < ICON_PEEK_BANKS; i++) {
			glLoadPeekIcon(i, tex().iconUnknownTexture()->palette(), tex().iconUnknownTexture()->bytes());
		}
		peekInitialized = true;
		zoomBanksReady = true;
		glGenTextures(ICON_ZOOM_BANKS, _zoomTexID);
		for (int i = 0; i < ICON_ZOOM_BANKS; i++) {
			glLoadZoomIcon(i, tex().iconUnknownTexture()->palette(), tex().iconUnknownTexture()->bytes());
		}
		zoomInitialized = zoomBanksReady;
		zoomModeDirect40 = zoomBanksReady;
	}

	// Safe to log here: main thread, and this is where VRAM exhaustion would first
	// show, since every bank is allocated at full TWL_TEX_HEIGHT above.
	if (iconBankAllocFailed)
		logPrint("Out of texture VRAM for icon banks!\n");

	// set initialized.
	initialized = true;
}

static inline void waitEarlyVBlank() {
	if (!vramSafeToUnmap() || REG_VCOUNT > 240)
		swiWaitForVBlank();
}

bool setIconZoomMode(bool direct40) {
	if (!ms().is3DSEnhanced())
		return false;
	if (direct40 == zoomModeDirect40)
		return true;

	waitEarlyVBlank();

	if (direct40) {
		// Replace 15 x 4 KB animated main banks with 15 x 0.5 KB static banks (frees 52.5 KB)
		glDeleteTextures(GRID3DS_VISIBLE, _iconTexID);
		glGenTextures(GRID3DS_VISIBLE, _iconTexID);
		for (int i = 0; i < GRID3DS_VISIBLE; i++) {
			if (!vramSafeToUnmap()) swiWaitForVBlank();
			glLoadIcon(i, tex().iconUnknownTexture()->palette(), tex().iconUnknownTexture()->bytes(), 32, true);
		}
		// Allocate 19 x 0.5 KB zoom banks (9.5 KB total -> ~48 KB Bank A headroom)
		zoomBanksReady = true;
		waitEarlyVBlank();
		glGenTextures(ICON_ZOOM_BANKS, _zoomTexID);
		for (int i = 0; i < ICON_ZOOM_BANKS; i++) {
			if (!vramSafeToUnmap()) swiWaitForVBlank();
			glLoadZoomIcon(i, tex().iconUnknownTexture()->palette(), tex().iconUnknownTexture()->bytes());
		}
		if (!zoomBanksReady) {
			// Roll back cleanly to 1..3-row animated mode if allocation failed
			waitEarlyVBlank();
			glDeleteTextures(ICON_ZOOM_BANKS, _zoomTexID);
			zoomInitialized = false;
			glDeleteTextures(GRID3DS_VISIBLE, _iconTexID);
			glGenTextures(GRID3DS_VISIBLE, _iconTexID);
			for (int i = 0; i < GRID3DS_VISIBLE; i++) {
				if (!vramSafeToUnmap()) swiWaitForVBlank();
				glLoadIcon(i, tex().iconUnknownTexture()->palette(), tex().iconUnknownTexture()->bytes(),
					   TWL_TEX_HEIGHT, true);
			}
			zoomModeDirect40 = false;
			return false;
		}
		zoomInitialized = true;
		zoomModeDirect40 = true;
		return true;
	} else {
		// Free zoom banks and restore 15 x 4 KB animated main banks
		if (zoomInitialized) {
			glDeleteTextures(ICON_ZOOM_BANKS, _zoomTexID);
			zoomInitialized = false;
		}
		glDeleteTextures(GRID3DS_VISIBLE, _iconTexID);
		glGenTextures(GRID3DS_VISIBLE, _iconTexID);
		for (int i = 0; i < GRID3DS_VISIBLE; i++) {
			if (!vramSafeToUnmap()) swiWaitForVBlank();
			glLoadIcon(i, tex().iconUnknownTexture()->palette(), tex().iconUnknownTexture()->bytes(),
				   TWL_TEX_HEIGHT, true);
		}
		zoomModeDirect40 = false;
		return true;
	}
}
