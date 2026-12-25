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

#include "common/array.h"
#include "common/textconsole.h"

#include "xentar/font.h"
#include "xentar/xentar.h"

namespace Xentar {

// The boxes and the texts are always drawn in the VRAM. While a back buffer is selected,
// they go to the last page of the VRAM that was

// ICP host function 0x42
void XentarEngine::boxFillRect(int x, int y, int width, int height, byte color) {
	getPage(_vramPage).fillRect(Common::Rect(x, y, x + width, y + height), color);
}

/**
 * Draw a frame, and its shadow on the right and below. The corners are included.
 *
 * ICP host function 0x44
 */
void XentarEngine::boxDrawFrameShadow(int left, int top, int right, int bottom, uint shadow) {
	Graphics::ManagedSurface &page = getPage(_vramPage);
	page.frameRect(Common::Rect(left, top, right + 1, bottom + 1), _boxColor);

	for (uint i = 0; i < shadow; ++i) {
		++right;
		page.vLine(right, ++top, bottom, _boxColor);
		page.hLine(++left, ++bottom, right, _boxColor);
	}
}

// ICP host function 0x2A
void XentarEngine::txtSetFgBg(byte color, byte background) {
	_textColor = color;
	_textBackground = background;
}

// ICP host functions 0xB6 and 0xB7
void XentarEngine::txtSetDefaultColors(byte color, byte background) {
	// TODO: The color of the shadow of the text, and the second color of the boxes
	txtSetFgBg(color, background);
	_boxColor = color;
}

// ICP host function 0x39
void XentarEngine::txtPuts(const Common::String &text) {
	// TODO: The control characters, the end of the line and the double-byte characters
	Graphics::ManagedSurface &page = getPage(_vramPage);
	for (uint i = 0; i < text.size(); ++i)
		_textCursor.x += SystemFont::drawChar(text[i], page, _textCursor, _textStyle, _textColor, _textBackground);
}

/**
 * Draw a text of the engine.
 *
 * ICP host function 0xCE
 *
 * @return its width
 */
uint XentarEngine::txtPrintSystem(uint message) {
	Common::Array<char> data;
	_systemTexts.getText(message, data);
	_icpScript.setCommonVariable(kCommonSpeaker, 0x16);

	Common::String text;
	msgAddText(text, data.data(), 0);
	txtPuts(text);

	return SystemFont::getTextWidth(text, _textStyle);
}

} // End of namespace Xentar
