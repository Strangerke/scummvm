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

#include "common/endian.h"
#include "common/stream.h"
#include "common/textconsole.h"
#include "graphics/managed_surface.h"

#include "xentar/font.h"

namespace Xentar {

void MessageFont::load(Common::SeekableReadStream &stream) {
	_data.resize(kCharCount + kCharCount * kLineHeight * 2);
	if (stream.read(_data.data(), _data.size()) != _data.size())
		error("MessageFont::load: The font is too short");
}

/**
 * Draw as many words as possible on a line. The line is justified, except when
 * the text ends on it.
 */
void MessageFont::drawLine(const char *&text, Graphics::Surface &dst, int y, byte color) const {
	const uint maxWidth = dst.w;

	// Find the words of the line. The space and the final 0 have no width in the font
	const char *cur = text;
	const char *end = text;
	uint width = 0;
	uint lineWidth = 0;
	do {
		byte charWidth;
		while ((charWidth = _data[(byte)*cur++]) != 0)
			width += charWidth + kCharSpacing;

		if (width > maxWidth)
			break;

		lineWidth = width - kCharSpacing;
		end = cur - 1;
		if (!*end)
			break;

		width += kSpaceWidth + kCharSpacing;
	} while (width < maxWidth);

	// The first word is too long
	if (end == text) {
		lineWidth = width;
		end = cur - 1;
	}

	// Share the free pixels between the characters. The last ones get the remainder
	uint count = end - text;
	uint extra = 0;
	uint remainder = 0;
	if (*end && count > 1 && maxWidth > lineWidth) {
		extra = (maxWidth - lineWidth) / (count - 1);
		remainder = (maxWidth - lineWidth) % (count - 1);
	}

	int x = 0;
	for (; count > 0; --count) {
		const byte c = *text++;
		drawChar(c, dst, x, y, color);

		x += (_data[c] ? _data[c] : (byte)kSpaceWidth) + kCharSpacing + extra;
		if (remainder && remainder + 1 == count) {
			++x;
			--remainder;
		}
	}

	// Skip the space
	if (*text)
		++text;
}

void MessageFont::drawChar(byte c, Graphics::Surface &dst, int x, int y, byte color, int rows) const {
	const byte *src = &_data[kCharCount + c * kLineHeight * 2];

	for (int row = 0; row < rows; ++row) {
		const uint16 bits = READ_BE_UINT16(src + row * 2);
		for (int i = 0; i < 16 && x + i < dst.w; ++i) {
			if (bits & (0x8000 >> i))
				dst.setPixel(x + i, y + row, color);
		}
	}
}

uint MessageFont::getCharWidth(byte c, uint style) const {
	return (_data[c] ? _data[c] : (byte)kSpaceWidth) + ((style & kTextShadow) ? 1 : 0);
}

uint MessageFont::getTextWidth(const Common::String &text, uint style) const {
	uint width = 0;
	for (uint i = 0; i < text.size(); ++i)
		width += getCharWidth(text[i], style) + (i ? kCharSpacing : 0);

	return width;
}

// Draw a character with its background. The shadow is one pixel below, on the right.
// Return the distance to the next character
uint MessageFont::drawShadowedChar(byte c, Graphics::ManagedSurface &dst, const Common::Point &pos, uint style, byte color, byte background, byte shadow) const {
	const uint advance = getCharWidth(c, style) + kCharSpacing;
	const bool hasShadow = (style & kTextShadow) != 0;

	dst.fillRect(Common::Rect(pos.x, pos.y, pos.x + advance, pos.y + kLineHeight + (hasShadow ? 1 : 0)), background);
	if (hasShadow)
		drawChar(c, *dst.surfacePtr(), pos.x + 1, pos.y + 1, shadow, kLineHeight - 1);
	drawChar(c, *dst.surfacePtr(), pos.x, pos.y, color);

	return advance;
}

uint SystemFont::getCharWidth(byte c, uint style) {
	if (!(style & kTextProportional))
		return 8;

	return kWidths[c] ? kWidths[c] : (byte)kSpaceWidth;
}

uint SystemFont::getCharAdvance(byte c, uint style) {
	return getCharWidth(c, style) + ((style & kTextProportional) ? kCharSpacing : 0);
}

uint SystemFont::getTextWidth(const Common::String &text, uint style) {
	const uint spacing = (style & kTextProportional) ? kCharSpacing : 0;

	uint width = 0;
	for (uint i = 0; i < text.size(); ++i)
		width += (text[i] == '\t' ? kTabWidth : getCharWidth(text[i], style)) + (i ? spacing : 0);

	return width;
}

/**
 * @return the distance to the next character
 */
uint SystemFont::drawChar(byte c, Graphics::ManagedSurface &dst, const Common::Point &pos, uint style, byte color, byte background,
		const byte *glyphs) {
	// TODO: The other styles: bold, wide, with a shadow...
	if (!glyphs)
		glyphs = kGlyphs;

	const bool proportional = (style & kTextProportional) != 0;
	const uint width = getCharWidth(c, style);
	const uint advance = getCharAdvance(c, style);
	// With a fixed width, the original draws whole bytes of the VRAM
	const int left = proportional ? pos.x : pos.x & ~7;

	dst.fillRect(Common::Rect(left, pos.y, left + advance, pos.y + kLineHeight), background);

	for (int row = 0; row < kLineHeight; ++row) {
		byte bits = glyphs[c * kLineHeight + row];
		if (style & kTextHalftone)
			bits &= (row & 1) ? 0xAA : 0x55;

		for (uint i = 0; i < width; ++i) {
			if (bits & (0x80 >> i))
				dst.setPixel(left + i, pos.y + row, color);
		}
	}

	return advance;
}

// Draw a bold character with an outline, over the picture. It has a fixed width.
void SystemFont::drawOutlinedChar(byte c, Graphics::ManagedSurface &dst, const Common::Point &pos, byte color, byte outline, const byte *glyphs) {
	if (!glyphs)
		glyphs = kGlyphs;

	byte rows[kLineHeight];
	for (int row = 0; row < kLineHeight; ++row) {
		const byte bits = glyphs[c * kLineHeight + row];
		rows[row] = bits | ((bits >> 1) & ~(bits << 1));
	}

	const int left = pos.x & ~7;
	for (int row = 0; row < kLineHeight; ++row) {
		byte mask = 0;
		if (row > 0)
			mask |= rows[row - 1] >> 1;
		if (row < kLineHeight - 1)
			mask |= rows[row + 1] << 1;
		mask &= ~rows[row];

		for (uint i = 0; i < 8; ++i) {
			if ((rows[row] | mask) & (0x80 >> i))
				dst.setPixel(left + i, pos.y + row, (mask & (0x80 >> i)) ? outline : color);
		}
	}
}

/**
 * Draw a character of the engine, which is twice as wide as the others.
 *
 * @param code double-byte character, from kFirstSymbol
 * @return the distance to the next character
 */
uint SystemFont::drawSymbol(uint16 code, Graphics::ManagedSurface &dst, const Common::Point &pos, byte color, byte background) {
	const uint symbol = code - kFirstSymbol;
	if (symbol >= kSymbolCount) {
		warning("SystemFont::drawSymbol: Unknown symbol %04X", code);
		return kSymbolWidth;
	}

	// TODO: The styles. Only the texts with a fixed width have symbols for now
	const int left = pos.x & ~7;
	dst.fillRect(Common::Rect(left, pos.y, left + kSymbolWidth, pos.y + kLineHeight), background);

	for (int row = 0; row < kLineHeight; ++row) {
		const uint16 bits = kSymbols[symbol * kLineHeight + row];
		for (uint i = 0; i < kSymbolWidth; ++i) {
			if (bits & (0x8000 >> i))
				dst.setPixel(left + i, pos.y + row, color);
		}
	}

	return kSymbolWidth;
}

} // End of namespace Xentar
