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

namespace Common {
class SeekableReadStream;
}

namespace Graphics {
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

} // End of namespace Xentar

#endif
