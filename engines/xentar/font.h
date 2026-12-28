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

#ifndef XENTAR_FONT_H
#define XENTAR_FONT_H

#include "common/array.h"
#include "common/str.h"

namespace Common {
struct Point;
class SeekableReadStream;
}

namespace Graphics {
class ManagedSurface;
struct Surface;
}

namespace Xentar {

/**
 * Large proportional font of the messages.
 *
 * The file has the width of the 256 characters, then their images: 20 lines of 16 pixels.
 */
class MessageFont {
public:
	enum {
		kLineHeight = 20
	};

	void load(Common::SeekableReadStream &stream);

	/**
	 * Draw as many words as possible on a line. The line is justified, except when
	 * the text ends on it.
	 *
	 * @param text	text, moved to the start of the next line
	 */
	void drawLine(const char *&text, Graphics::Surface &dst, int y, byte color) const;

private:
	enum {
		kCharCount = 256,
		kSpaceWidth = 6,
		kCharSpacing = 1
	};

	void drawChar(byte c, Graphics::Surface &dst, int x, int y, byte color) const;

	Common::Array<byte> _data;
};

/** Style of the texts drawn with SystemFont */
enum TextStyle {
	kTextProportional = 1,
	kTextHalftone = 0x20	///< every other pixel, for what can't be used
};

/**
 * Small font of the menus. Its characters have 16 lines of 8 pixels.
 *
 * The background is drawn too.
 */
class SystemFont {
public:
	enum {
		kLineHeight = 16
	};

	/**
	 * @param glyphs other font to use, with the same size, or nullptr
	 * @return the distance to the next character
	 */
	static uint drawChar(byte c, Graphics::ManagedSurface &dst, const Common::Point &pos, uint style, byte color, byte background,
		const byte *glyphs = nullptr);
	/**
	 * Draw a character of the engine, which is twice as wide as the others.
	 *
	 * @param code double-byte character, from kFirstSymbol
	 * @return the distance to the next character
	 */
	static uint drawSymbol(uint16 code, Graphics::ManagedSurface &dst, const Common::Point &pos, byte color, byte background);
	static const uint kTabWidth = 16;

	static uint getTextWidth(const Common::String &text, uint style);
	/** @return the distance from a character to the next one */
	static uint getCharAdvance(byte c, uint style);

	enum {
		kCharCount = 256
	};

private:
	enum {
		kFirstSymbol = 0xEB9F,
		kSymbolCount = 14,
		kSymbolWidth = 16,
		kSpaceWidth = 4,
		kCharSpacing = 1	///< only when the text is proportional
	};

	static uint getCharWidth(byte c, uint style);

	// In the executable of the original
	static const byte kWidths[kCharCount];
	static const byte kGlyphs[kCharCount * kLineHeight];
	static const uint16 kSymbols[kSymbolCount * kLineHeight];
};

} // End of namespace Xentar

#endif
