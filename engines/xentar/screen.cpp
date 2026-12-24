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

#include "common/events.h"
#include "common/system.h"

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

void XentarEngine::pollEvents() {
	Common::Event event;
	while (_eventMan->pollEvent(event)) {
		switch (event.type) {
		case Common::EVENT_KEYDOWN:
		case Common::EVENT_KEYUP:
			// The original keeps the last code of the keyboard, which also sends one on release
			_keyboardUsed = true;
			break;
		case Common::EVENT_LBUTTONUP:
			++_leftClicks;
			break;
		case Common::EVENT_RBUTTONUP:
			++_rightClicks;
			break;
		default:
			break;
		}
	}
}

// Wait for the next frame of the VGA, at 70 Hz
void XentarEngine::waitVRetrace() {
	const uint32 frame = _system->getMillis() * 7 / 100;

	pollEvents();
	_screen->update();

	while (_system->getMillis() * 7 / 100 == frame)
		_system->delayMillis(1);
}

// ICP host function 0x65
void XentarEngine::inputFlush() {
	pollEvents();
	_keyboardUsed = false;
}

// ICP host functions 0x47 and 0x48
uint XentarEngine::takeClicks(uint &clicks) {
	const uint result = clicks;
	clicks = 0;
	return result;
}

// ICP host function 0x51
void XentarEngine::picDraw(uint picture, PaletteMode paletteMode) {
	uint first = 0;
	for (uint i = 0; i < ARRAYSIZE(kPictureVolumes); ++i) {
		if (picture <= kPictureVolumes[i].last) {
			uint volume = kPictureVolumes[i].volume;
			uint entry = picture - first;

			if (volume == kVolPic1) {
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

// ICP host function 0x71. It makes the screen black, before drawing the next picture
void XentarEngine::palSetCurrent() {
	setPalette16(kBlackPalette);
}

/**
 * Fade between two packed palettes.
 *
 * @param step	change of the 6-bit components at each step
 * @param delay	additional wait per frame, in quarters of a millisecond
 */
void XentarEngine::palFade(const byte *to, const byte *from, uint step, uint delay) {
	// TODO: The two other fade modes, and the solid colors and current palette as arguments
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

// ICP host function 0x74
void XentarEngine::screenClear() {
	// TODO: Select the page to clear
	_screen->clear(0);
}

// ICP host function 0x75
void XentarEngine::backbufClear() {
	_backBuffer.clear(0);
}

// ICP host function 0xEC. Show the company logo, until a time in milliseconds, a key or a click
void XentarEngine::logoShow(uint duration) {
	// TODO: Select the first page
	palSetCurrent();
	picDraw(0x185, kPaletteStore);
	// TODO: Play music 1
	palFadeIn();
	inputFlush();

	byte palette[kUnpackedPaletteSize];
	unpackPalette(_gph.getScenePalette(), palette);

	const uint32 start = _system->getMillis();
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

		// TODO: Draw the sparkles
		waitVRetrace();
	}

	// TODO: Fade the music out
}

} // End of namespace Xentar
