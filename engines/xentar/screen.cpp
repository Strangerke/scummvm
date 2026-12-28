/* ScummVM - Graphic Adventure Engine
 *
 * ScummVM is the legal property of its developers, whose names
 * are too numerous to list here. Please refer to the COPYRIGHT
 * file distributed with this source distribution.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 *
 */

#include "common/ptr.h"
#include "common/stream.h"
#include "common/system.h"
#include "common/textconsole.h"

#include "xentar/xentar.h"

namespace Xentar {

/** Size of a palette once unpacked: 6-bit blue, red and green of each color */
static const uint kUnpackedPaletteSize = kPaletteColors * 3;

static const byte kBlackPalette[kPackedPaletteSize] = {};

/** Where the pictures are, from their global number */
static const struct {
	uint16 last;	///< number of the last picture of the volume
	byte volume;
} kPictureVolumes[] = {
	{ 15, kVolCel }, { 162, kVolChp }, { 207, kVolEnm }, { 303, kVolPic1 }, { 325, kVolOpen },
	{ 333, kVolEnd }, { 370, kVolFace }, { 392, kVolEtc }, { 411, kVolOpenF }, { 426, kVolDemoF }
};

/** Pictures in the four volumes from kVolPic1, which share one range of numbers */
static const byte kPicVolumeCounts[] = { 20, 17, 29, 30 };

/** Small light of the logo, which flies from the center to the border of the screen */
struct XentarEngine::Sparkle {
	// Bresenham's algorithm. X and Y are swapped when the line is more vertical than horizontal,
	// and the horizontal positions are in units of 2 pixels
	int16 x, y;
	int16 endX;
	int16 dx, dy;
	int16 error;
	int16 stepX, stepY;
	bool swapped;

	uint16 delay;			///< passes to wait before moving
	byte speed;				///< moves in 24 passes
	byte speedCounter;
	byte position;			///< progress to the next move, in 24ths
	byte color;
	byte colorCounter;
	bool active;
	bool drawn;				///< to be erased at the next move
};

static void unpackPalette(const byte *packed, byte *palette) {
	for (uint i = 0; i < kPaletteColors; ++i) {
		const byte r = packed[i * 2] >> 4;
		const byte g = packed[i * 2 + 1] & 15;
		const byte b = packed[i * 2] & 15;

		*palette++ = (b << 2) | (b & 3);
		*palette++ = (r << 2) | (r & 3);
		*palette++ = (g << 2) | (g & 3);
	}
}

void XentarEngine::setUnpackedPalette(const byte *palette) {
	byte rgb[kPaletteColors * 3];

	for (uint i = 0; i < kUnpackedPaletteSize; i += 3) {
		rgb[i] = (palette[i + 1] << 2) | (palette[i + 1] >> 4);
		rgb[i + 1] = (palette[i + 2] << 2) | (palette[i + 2] >> 4);
		rgb[i + 2] = (palette[i] << 2) | (palette[i] >> 4);
	}

	_screen->setPalette(rgb, 0, kPaletteColors);
}

uint16 XentarEngine::getTicks() const {
	return (uint64)_system->getMillis() * 256 / 1000;
}

// Keep the window alive while the game waits
void XentarEngine::idle() {
	pollEvents();

	const uint32 frame = _system->getMillis() * 7 / 100;
	if (frame != _lastFrame) {
		_lastFrame = frame;
		_screen->update();
	}

	_system->delayMillis(1);
}

// ICP host function 0x1B
void XentarEngine::delay(uint duration) {
	const uint32 start = _system->getMillis();
	while (_system->getMillis() - start < duration && !shouldQuit())
		idle();
}

/**
 * Start a timer in the script memory.
 *
 * The original has 8 bytes for it too, but counts in ticks of 1/1024 s below one second,
 * and in ticks of the BIOS from there.
 *
 * ICP host function 0x19
 */
void XentarEngine::timerSet(uint16 timer, uint duration) {
	const uint32 now = _system->getMillis();
	_icpScript.setWord(timer, now & 0xFFFF);
	_icpScript.setWord(timer + 2, now >> 16);
	_icpScript.setWord(timer + 4, duration);
	_icpScript.setWord(timer + 6, 0);
}

// ICP host function 0x1C
bool XentarEngine::timerIsElapsed(uint16 timer) const {
	const uint32 start = _icpScript.getWord(timer) | (_icpScript.getWord(timer + 2) << 16);
	return _system->getMillis() - start >= _icpScript.getWord(timer + 4);
}

// Wait for the next frame of the VGA, at 70 Hz
void XentarEngine::waitVRetrace() {
	const uint32 frame = _system->getMillis() * 7 / 100;

	pollEvents();
	_screen->update();

	while (_system->getMillis() * 7 / 100 == frame)
		_system->delayMillis(1);
}

// ICP host function 0x51
void XentarEngine::picDraw(uint picture, PaletteMode paletteMode) {
	uint first = 0;
	for (uint i = 0; i < ARRAYSIZE(kPictureVolumes); ++i) {
		if (picture <= kPictureVolumes[i].last) {
			uint volume = kPictureVolumes[i].volume;
			uint entry = picture - first;

			if (volume == kVolPic1) {
				_animSet = entry;
				for (uint j = 0; j < ARRAYSIZE(kPicVolumeCounts) && entry >= kPicVolumeCounts[j]; ++j) {
					entry -= kPicVolumeCounts[j];
					++volume;
				}
			}

			gphLoadDraw(volume, entry, paletteMode);
			return;
		}

		first = kPictureVolumes[i].last + 1;
	}
}

/**
 * Draw a picture in the back buffer, without its palette.
 *
 * ICP host function 0x50
 *
 * @param picture does nothing when it's negative
 */
void XentarEngine::picShow(int picture) {
	if (picture < 0)
		return;

	const bool usePage = _drawPage < kPageBack;
	if (usePage)
		pagePush(kPageBack);

	picDraw(picture, kPaletteIgnore);

	if (usePage)
		pagePop();
}

/**
 * Start a scene outside of the map: show a picture, and load its animations. The scripts choose the ones to play.
 *
 * ICP host function 0x90
 */
void XentarEngine::sceneSetBackground(uint picture) {
	cursorHide();
	palFadeOut();
	pageSelect(kPageVram);
	screenClear();

	// The map has to be drawn again after the scene
	setDirtyFlags(0xFF);
	_icpScript.setCommonByte(kCommonMessageFlags, 0);
	_icpScript.setCommonByte(kCommonAnimPaused, 0);
	_anims.stopAll();
	_anims.free();

	picDraw(picture, kPaletteStore);
	palFadeIn();
	animLoad(kVolPicA, kVolAsq, _animSet);
	cursorRestore();
}

/**
 * Replace a part of the scene by a picture. It's drawn in the back buffer first, so it appears at once.
 *
 * ICP host function 0x8B
 */
void XentarEngine::picShowOver(uint picture) {
	pageSelect(kPageBack);

	// The position of the picture gives the part of the back buffer to keep
	_gphHeaderOnly = true;
	picDraw(picture, kPaletteStore);
	_gphHeaderOnly = false;
	const uint16 view = backbufSaveView();

	picDraw(picture, kPaletteStore);
	waitVRetrace();
	const Common::Rect &rect = _gph.getRect();
	copyArea(kPageVram, Common::Point(rect.left, rect.top), kPageBack, rect);

	backbufRestoreView(view);
	pageSelect(kPageVram);
}

// ICP host function 0x5F. Draw the frame of the screen again, when a script asked for it
void XentarEngine::picShowPending() {
	if (!_icpScript.getCommonByte(kCommonPicturePending))
		return;

	picShow(0x71);
	_icpScript.setByte(IcpScript::getCommonPointer(kCommonPicturePending), 0);
}

/**
 * Copy a part of the hidden page to the screen, in 16 frames. Each one has
 * one line out of 8, and one group of 8 pixels out of 2.
 */
void XentarEngine::screenDissolve(const Common::Rect &rect) {
	for (uint frame = 0; frame < 16 && !shouldQuit(); ++frame) {
		waitVRetrace();

		const int firstLine = (frame / 2) % 4 + (frame & 1) * 4;
		const int firstColumn = ((frame & 1) ^ (frame / 8)) * 8;
		for (int y = rect.top + firstLine; y < rect.bottom; y += 8) {
			for (int x = rect.left + firstColumn; x < rect.right; x += 16)
				copyArea(kPageVram, Common::Point(x, y), kPageHidden, Common::Rect(x, y, x + 8, y + 1));
		}
	}
}

/**
 * The same, for the part of the screen used by the last picture.
 *
 * ICP host function 0x98
 */
void XentarEngine::screenDissolveView() {
	const int x = _icpScript.getCommonWord(kCommonViewXBytes) * 8;
	const int y = _icpScript.getCommonWord(kCommonViewY);
	screenDissolve(Common::Rect(x, y, x + _icpScript.getCommonWord(kCommonViewWidthBytes) * 8,
		y + _icpScript.getCommonWord(kCommonViewHeight)));
}

// ICP host function 0x71. It makes the screen black, before drawing the next picture
void XentarEngine::palSetCurrent() {
	setPalette16(kBlackPalette);
}

/**
 * Get the palette of a script, for a fade.
 *
 * @param argument near pointer to a packed palette, or a solid color, from 0 to 7
 */
void XentarEngine::palGetArgument(uint16 argument, byte *palette) const {
	// The original also has a value for the end of the last fade, but no script uses it
	for (uint i = 0; i < kPaletteColors; ++i) {
		if (argument <= 7) {
			palette[i * 2] = ((argument & 2) ? 0xF0 : 0) | ((argument & 1) ? 0x0F : 0);
			palette[i * 2 + 1] = (argument & 4) ? 0x0F : 0;
		} else {
			palette[i * 2] = _icpScript.getByte(argument + i * 2);
			palette[i * 2 + 1] = _icpScript.getByte(argument + i * 2 + 1);
		}
	}
}

/**
 * Fade between two packed palettes.
 *
 * @param step	change of the 6-bit components at each step
 * @param delay	additional wait per frame, in quarters of a millisecond
 */
void XentarEngine::palFade(const byte *to, const byte *from, uint step, uint delay) {
	// TODO: The two other fade modes
	byte target[kUnpackedPaletteSize], palette[kUnpackedPaletteSize];
	unpackPalette(to, target);
	unpackPalette(from, palette);

	step = CLIP<uint>(step, 1, 63);

	bool done = false;
	while (!done && !shouldQuit()) {
		done = true;

		// Each component is changed in its own frame
		for (uint channel = 0; channel < 3; ++channel) {
			waitVRetrace();
			setUnpackedPalette(palette);
			_system->delayMillis(delay / 4);

			for (uint i = channel; i < kUnpackedPaletteSize; i += 3) {
				if (palette[i] < target[i])
					palette[i] = MIN<uint>(palette[i] + step, target[i]);
				else
					palette[i] = MAX<int>(palette[i] - (int)step, target[i]);

				if (palette[i] != target[i])
					done = false;
			}
		}
	}

	waitVRetrace();
	setUnpackedPalette(palette);
}

// ICP host function 0x72
void XentarEngine::palFadeIn() {
	palFade(_gph.getScenePalette(), kBlackPalette, 4, 2);
	_gph.showScenePalette();
}

// ICP host function 0x73
void XentarEngine::palFadeOut() {
	palFade(kBlackPalette, _gph.getShownPalette(), 4, 2);
	palSetCurrent();
}

/**
 * Show a palette, then darken one of its components. The next call does the next component.
 *
 * @return false when the palette was already black
 */
bool XentarEngine::palDimRotate(byte *palette, uint amount) {
	setUnpackedPalette(palette);

	bool result = false;
	for (uint i = 0; i < kUnpackedPaletteSize; ++i) {
		if (palette[i])
			result = true;
	}

	for (uint i = _dimChannel; i < kUnpackedPaletteSize; i += 3)
		palette[i] = palette[i] > amount ? palette[i] - amount : 0;

	_dimChannel = (_dimChannel + 1) % 3;
	return result;
}

// ICP host function 0xAC
void XentarEngine::pageSelect(uint page) {
	// The original swaps the two back buffers, so the last one is also used while
	// the page is in the VRAM
	if (page >= kPageBack)
		_backBuffer = page - kPageBack;
	else
		_vramPage = page;
	_drawPage = page;
	_icpScript.setCommonVariable(kCommonDrawPage, page);
}

// ICP host function 0xAA. Select a page until the next pagePop()
void XentarEngine::pagePush(uint page) {
	_pages.push(_drawPage);
	pageSelect(page);
}

// ICP host function 0xAB
void XentarEngine::pagePop() {
	if (!_pages.empty())
		pageSelect(_pages.pop());
}

Graphics::ManagedSurface &XentarEngine::getPage(uint page) {
	if (page == kPageVram)
		return *_screen;

	return page == kPageHidden ? _hiddenPage : _backBuffers[_backBuffer];
}

/** @param masked don't copy the pixels with the transparent color */
void XentarEngine::copyArea(uint dstPage, const Common::Point &dst, uint srcPage, const Common::Rect &src, bool masked) {
	const uint kTransparentColor = 8;

	if (masked)
		getPage(dstPage).transBlitFrom(getPage(srcPage), src, dst, kTransparentColor);
	else
		getPage(dstPage).blitFrom(getPage(srcPage), src, dst);
}

/**
 * Load a set of animations, with the picture that has their images.
 *
 * ICP host function 0x0A
 */
void XentarEngine::animLoad(uint gphVolume, uint animVolume, uint entry) {
	_anims.free();

	const uint page = _drawPage;
	pageSelect(kPageHidden);
	gphLoadDraw(gphVolume, entry, kPaletteStore);
	pageSelect(page);

	if (gphVolume == kVolEtc)
		entry = 0x5F;

	const bool useRatedArt = _icpScript.getCommonByte(kCommonUseRatedArt) != 0;
	Common::ScopedPtr<Common::SeekableReadStream> stream(_volumes.load(animVolume, entry, useRatedArt));
	_anims.load(stream.get());
}

// ICP host function 0x74. The back buffer is never cleared here
void XentarEngine::screenClear() {
	_screen->clear(0);
}

// ICP host function 0x75
void XentarEngine::backbufClear() {
	_backBuffers[_backBuffer].clear(0);
}

/**
 * Keep the content of the back buffer, while a script uses it for something else.
 *
 * ICP host function 0xF8
 */
void XentarEngine::backbufSwapOut() {
	_swappedBuffer.copyFrom(_backBuffers[_backBuffer]);
}

// ICP host function 0xF9
void XentarEngine::backbufSwapIn() {
	if (_swappedBuffer.empty())
		return;

	_backBuffers[_backBuffer].blitFrom(_swappedBuffer);
	_swappedBuffer.free();
}

/**
 * Show the VRAM from another place than the start of the screen, to shake the picture.
 * It has the screen, then the hidden page, then a small part that isn't used.
 *
 * ICP host function 0xF5
 *
 * @param offset in bytes. The ones after kLastOffset are negative: the picture moves down or to the right
 */
void XentarEngine::screenShowFrom(uint16 offset) {
	const uint kLastOffset = 0x8300;
	const uint kLineBytes = 80;
	const uint kPageBytes = kLineBytes * 400;

	// Improvement: only the earthquake uses this function. Its script makes the offset
	// from two unsigned bytes, a number of 4 lines and a number of 8 pixels. Read them as signed instead
	// In the first map, when rescuing Mona, the screen shakes when displaying the bandits.
	// Without this, the screen was jumping only to the up and to the right, and that values that should 
	// be negative were making the screen jump look really bad. Now it's smooth and multidirectional,
	// and looks like something expected.
	const int kStepBytes = kLineBytes * 4;
	int16 rows = offset / kStepBytes;
	int16 columns = offset % kStepBytes;
	// 256 * 320 is 16384 after the overflow on 16 bits
	if (rows > 24) {
		rows = (offset - 0x4000) / kStepBytes;
		columns = (offset - 0x4000) % kStepBytes;
		if (columns < 0) {
			columns += kStepBytes;
			--rows;
		}
	}
	if (columns >= 128)
		columns -= 256;
	offset = rows * kStepBytes + columns;
	// End of improvement

	if (offset) {
		// Lines before the start of the screen. The remaining bytes only move the picture when there are none
		const uint linesBefore = (offset > kLastOffset) ? (0x10000 - offset) / kLineBytes : 0;

		Graphics::ManagedSurface view(_screen->w, _screen->h, _screen->format);
		for (int y = 0; y < view.h; ++y) {
			uint16 src = offset + y * kLineBytes;
			if (linesBefore && y >= (int)linesBefore)
				src = (y - linesBefore) * kLineBytes;

			for (uint x = 0; x < kLineBytes; ++x, ++src) {
				if (src >= kPageBytes * 2)
					continue;

				const Graphics::ManagedSurface &page = (src < kPageBytes) ? *_screen : _hiddenPage;
				const uint pos = src % kPageBytes;
				memcpy(view.getBasePtr(x * 8, y), page.getBasePtr(pos % kLineBytes * 8, pos / kLineBytes), 8);
			}
		}

		_system->copyRectToScreen(view.getPixels(), view.pitch, 0, 0, view.w, view.h);
	} else {
		_screen->makeAllDirty();
	}

	// The original waits for the current frame, and for the first one with the new place
	waitVRetrace();
	waitVRetrace();
}

/**
 * Keep the part of the back buffer where the last picture is.
 *
 * ICP host function 0x7A
 *
 * @return its number, for backbufRestoreView() or farFree()
 */
uint16 XentarEngine::backbufSaveView() {
	const Common::Point pos(_icpScript.getCommonWord(kCommonViewXBytes) * 8, _icpScript.getCommonWord(kCommonViewY));
	const uint width = _icpScript.getCommonWord(kCommonViewWidthBytes) * 8;
	const uint height = _icpScript.getCommonWord(kCommonViewHeight);

	for (uint i = 0; i < kMaxSavedViews; ++i) {
		Graphics::ManagedSurface &view = _savedViews[i];
		if (!view.empty())
			continue;

		const Graphics::ManagedSurface &buffer = _backBuffers[_backBuffer];
		view.create(width, height, buffer.format);
		view.blitFrom(buffer, Common::Rect(pos.x, pos.y, pos.x + width, pos.y + height), Common::Point());
		return i + 1;
	}

	error("XentarEngine::backbufSaveView: Too many saved views");
}

// ICP host function 0x7B
void XentarEngine::backbufRestoreView(uint16 view) {
	const Common::Point pos(_icpScript.getCommonWord(kCommonViewXBytes) * 8, _icpScript.getCommonWord(kCommonViewY));

	if (view && view <= kMaxSavedViews)
		_backBuffers[_backBuffer].blitFrom(_savedViews[view - 1], pos);
	farFree(view);
}

/**
 * Allocate memory outside the segment of the variables. The segments given to the scripts
 * are only numbers: the saved views come first, then these blocks.
 *
 * ICP host function 0xA4
 */
uint16 XentarEngine::farAlloc(uint32 size) {
	for (uint i = 0; i < kMaxFarBlocks; ++i) {
		if (_farBlocks[i].empty()) {
			_farBlocks[i].resize(size);
			return kMaxSavedViews + 1 + i;
		}
	}

	error("XentarEngine::farAlloc: Too many blocks");
}

/** @return the block given by farAlloc(), or null for any other segment */
Common::Array<byte> *XentarEngine::getFarBlock(uint16 segment) {
	if (segment <= kMaxSavedViews || segment > kMaxSavedViews + kMaxFarBlocks)
		return nullptr;

	return &_farBlocks[segment - kMaxSavedViews - 1];
}

// ICP host function 0xA6. In the original, the views are in memory given by farAlloc()
void XentarEngine::farFree(uint16 segment) {
	if (segment && segment <= kMaxSavedViews)
		_savedViews[segment - 1].free();
	else if (Common::Array<byte> *block = getFarBlock(segment))
		block->clear();
}

/**
 * Show a part of the back buffer in 128 frames, a few pixels at a time.
 *
 * ICP host function 0xED
 *
 * @param rect	offset in the script memory: left, top, width and height
 */
void XentarEngine::titleEffectA(uint16 rect) {
	const int left = _icpScript.getWord(rect) & ~7;
	const int top = _icpScript.getWord(rect + 2);
	const int right = left + (_icpScript.getWord(rect + 4) & ~7);
	const int bottom = top + ((_icpScript.getWord(rect + 6) + 15) & ~15);

	_titleRect = Common::Rect(left, top, right, bottom);
	_titleRect.clip(Common::Rect(_screen->w, _screen->h));
	titleEffect(false);
}

// ICP host function 0xEE. Clear the part shown by titleEffectA(), in the same way
void XentarEngine::titleEffectB() {
	titleEffect(true);
}

void XentarEngine::titleEffect(bool clear) {
	// Pixels already changed in each group of 8, for 16 lines
	byte masks[16] = {};
	uint line = 0;
	byte bit = 0x80;

	for (uint frame = 0; frame < 128 && !shouldQuit(); ++frame) {
		masks[line] |= bit;

		if (!clear)
			waitVRetrace();

		for (int y = _titleRect.top + line; y < _titleRect.bottom; y += 16) {
			const byte *src = (const byte *)_backBuffers[_backBuffer].getBasePtr(0, y);
			byte *dst = (byte *)_screen->getBasePtr(0, y);
			for (int x = _titleRect.left; x < _titleRect.right; ++x) {
				if (masks[line] & (0x80 >> (x & 7)))
					dst[x] = clear ? 0 : src[x];
			}
		}
		_screen->addDirtyRect(_titleRect);

		if (clear)
			waitVRetrace();

		// Rotate the bit, and go one line further after each turn
		if (bit & 0x80)
			++line;
		bit = (bit << 1) | (bit >> 7);
		line = (line + 5) & 15;
	}
}

// Copy lines of the last picture from the back buffer to the screen
void XentarEngine::copyRows(uint dstRow, uint srcRow, uint count) {
	const uint x = _icpScript.getCommonWord(kCommonViewXBytes) * 8;
	const uint width = _icpScript.getCommonWord(kCommonViewWidthBytes) * 8;

	_screen->blitFrom(_backBuffers[_backBuffer], Common::Rect(x, srcRow, x + width, srcRow + count), Common::Point(x, dstRow));
}

/**
 * Move the lines of text of the last picture, all at the same time, until they are
 * completely shown or hidden.
 *
 * ICP host function 0xEF
 *
 * @param rows	offset in the script memory: where the lines of text after the first one start.
 *				The last value has its bit 15 set, or is 0xFFFF when there is none
 * @param hide	move the text down to hide it, instead of up to show it
 * @return the offset of the values for the next picture
 */
uint16 XentarEngine::titleDrawStep(uint16 rows, bool hide) {
	uint16 starts[6];
	uint count = 0;
	uint16 height = 0xFFFF;

	uint16 row = _icpScript.getCommonWord(kCommonViewY);
	const uint16 end = row + _icpScript.getCommonWord(kCommonViewHeight);
	starts[count++] = row;

	while (count < ARRAYSIZE(starts)) {
		const uint16 value = _icpScript.getWord(rows);
		rows += 2;
		if (value == 0xFFFF)
			break;

		// The smallest line of text gives the height for all of them
		const uint16 next = value & 0x7FFF;
		height = MIN<uint16>(height, next - row);
		starts[count++] = row = next;

		if (value & 0x8000)
			break;
	}
	height = MIN<uint16>(height, end - row);

	for (uint step = 1; step <= height && !shouldQuit(); ++step) {
		waitVRetrace();

		for (uint i = 0; i < count; ++i) {
			if (!hide)
				copyRows(starts[i] + height - step, starts[i], step);
			else if (step < height)
				copyRows(starts[i] + step, starts[i], height - step);
		}
	}

	return rows;
}

/**
 * Draw a pixel, only on the color 0 unless it's to erase it.
 *
 * @return whether the pixel was drawn
 */
bool XentarEngine::plotPixel(int x, int y, byte color) {
	// The original can go one line too low, which isn't visible
	if (x < 0 || x >= _screen->w || y < 0 || y >= _screen->h)
		return true;

	byte *pixel = (byte *)_screen->getBasePtr(x, y);
	if (color && *pixel)
		return false;

	*pixel = color;
	return true;
}

void XentarEngine::sparklePlot(Sparkle &sparkle, byte color) {
	const int x = sparkle.swapped ? sparkle.y : sparkle.x;
	const int y = sparkle.swapped ? sparkle.x : sparkle.y;
	sparkle.drawn = plotPixel(x * 2, y, color);
}

// Start a sparkle in the center, towards a random point of the border
void XentarEngine::sparkleStart(Sparkle &sparkle) {
	const int kWidth = 320, kHeight = 400;

	int endX, endY;
	int border = _random.getRandomNumber(2 * kWidth + 2 * kHeight);
	if (border < 2 * kWidth) {
		endX = border % kWidth;
		endY = border < kWidth ? 0 : kHeight - 1;
	} else {
		border -= 2 * kWidth;
		endX = border < kHeight ? 0 : kWidth - 1;
		endY = border < kHeight ? border : border - kHeight;
	}

	sparkle.x = kWidth / 2;
	sparkle.y = kHeight / 2;
	sparkle.stepX = endX >= sparkle.x ? 1 : -1;
	sparkle.stepY = endY >= sparkle.y ? 1 : -1;
	sparkle.dx = ABS(endX - sparkle.x);
	sparkle.dy = ABS(endY - sparkle.y);

	sparkle.swapped = sparkle.dx < sparkle.dy;
	if (sparkle.swapped) {
		SWAP(sparkle.x, sparkle.y);
		SWAP(endX, endY);
		SWAP(sparkle.stepX, sparkle.stepY);
		SWAP(sparkle.dx, sparkle.dy);
	}

	sparkle.endX = endX;
	sparkle.error = 2 * sparkle.dy - sparkle.dx;
	sparkle.color = 4;
	sparkle.active = true;
	sparklePlot(sparkle, sparkle.color);

	sparkle.speed = _random.getRandomNumber(20) + 4;
	sparkle.speedCounter = 0;
}

void XentarEngine::sparkleMove(Sparkle &sparkle) {
	if (sparkle.speedCounter++ >= 8) {
		sparkle.speedCounter = 0;
		if (sparkle.speed < 24)
			++sparkle.speed;
	}

	if (sparkle.drawn)
		sparklePlot(sparkle, 0);

	if (sparkle.x == sparkle.endX) {
		sparkle.active = false;
		return;
	}

	sparkle.x += sparkle.stepX;
	if (sparkle.error >= 0) {
		sparkle.y += sparkle.stepY;
		sparkle.error += 2 * (sparkle.dy - sparkle.dx);
	} else {
		sparkle.error += 2 * sparkle.dy;
	}

	sparklePlot(sparkle, sparkle.color);

	if (sparkle.color < 15 && ++sparkle.colorCounter >= 8) {
		sparkle.colorCounter = 0;
		++sparkle.color;
	}
}

void XentarEngine::sparklesUpdate(Sparkle *sparkles, uint count) {
	for (uint i = 0; i < count; ++i) {
		Sparkle &sparkle = sparkles[i];
		if (!sparkle.active)
			sparkleStart(sparkle);

		if (sparkle.delay) {
			--sparkle.delay;
			continue;
		}

		sparkle.position += sparkle.speed;
		if (sparkle.position >= 24) {
			sparkle.position -= 24;
			sparkleMove(sparkle);
		}
	}

	_screen->addDirtyRect(Common::Rect(_screen->w, _screen->h));
}

// ICP host function 0xEC. Show the company logo, until a time in milliseconds, a key or a click
void XentarEngine::logoShow(uint duration) {
	pageSelect(kPageVram);
	palSetCurrent();
	picDraw(0x185, kPaletteStore);
	// TODO: Play music 1
	palFadeIn();
	inputFlush();

	Sparkle sparkles[64] = {};
	for (uint i = 0; i < ARRAYSIZE(sparkles); ++i)
		sparkles[i].delay = _random.getRandomNumber(128);

	byte palette[kUnpackedPaletteSize];
	unpackPalette(_gph.getScenePalette(), palette);

	const uint32 start = _system->getMillis();
	uint32 sparklePasses = 0;
	bool fading = false;
	while (!shouldQuit()) {
		if (fading) {
			if (!palDimRotate(palette, 1))
				break;
		} else if (_system->getMillis() - start >= duration) {
			fading = true;
		}

		if (_keyboardUsed || takeClicks(_leftClicks) || takeClicks(_rightClicks))
			fading = true;

		// 128 passes per second
		for (; sparklePasses < (_system->getMillis() - start) * 16 / 125; ++sparklePasses)
			sparklesUpdate(sparkles, ARRAYSIZE(sparkles));

		waitVRetrace();
	}

	// TODO: Fade the music out
}

/**
 * Prepare the frame of the fights, in the second back buffer. It depends on the place.
 *
 * ICP host function 0x57
 *
 * @param frame	from 1 to 6
 */
void XentarEngine::uiSetFrame(uint frame) {
	const uint kFrameCount = 6;
	const uint kFirstPicture = 0x175;

	const uint index = (frame >= 1 && frame <= kFrameCount) ? frame - 1 : 0;
	if (_icpScript.getCommonWord(kCommonFrame) == index)
		return;

	_icpScript.setCommonVariable(kCommonFrame, index);
	pagePush(kPageBack2);
	picDraw(kFirstPicture + index, kPaletteStore);
	pagePop();
}

} // End of namespace Xentar
