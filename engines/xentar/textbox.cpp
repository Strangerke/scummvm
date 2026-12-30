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

#include "common/file.h"
#include "common/system.h"
#include "common/textconsole.h"

#include "xentar/font.h"
#include "xentar/xentar.h"

namespace Xentar {

/** For XentarEngine::txtPutsAligned(). The text is on the left when it's 0 */
enum TextAlign {
	kAlignCenter = 1,
	kAlignRight = 2,
	kAlignClear = 4		///< also draw the background on both sides
};

// The boxes and the texts are always drawn in the VRAM. While a back buffer is selected,
// they go to the last page of the VRAM that was used.

// ICP host function 0x42
void XentarEngine::boxFillRect(int x, int y, int width, int height, byte color) {
	getPage(_vramPage).fillRect(Common::Rect(x, y, x + width, y + height), color);
}

/** Change the colors of an area with a XOR. The second call restores them. */
void XentarEngine::boxInvert(Common::Rect rect, byte color) {
	Graphics::ManagedSurface &page = getPage(_vramPage);
	rect.clip(Common::Rect(page.w, page.h));

	for (int y = rect.top; y < rect.bottom; ++y) {
		byte *pixels = (byte *)page.getBasePtr(rect.left, y);
		for (int x = 0; x < rect.width(); ++x)
			pixels[x] ^= color;
	}

	page.addDirtyRect(rect);
}

// ICP host function 0x46
// Draw a frame. The corners are included, and the thickness goes inside.
void XentarEngine::boxDrawFrame(int left, int top, int right, int bottom, uint thickness) {
	Common::Rect rect(left, top, right + 1, bottom + 1);
	do {
		getPage(_vramPage).frameRect(rect, _boxColor);
		rect.grow(-1);
	} while (thickness-- > 1);
}

// ICP host function 0x44
// Draw a frame, and its shadow on the right and below. The corners are included.
void XentarEngine::boxDrawFrameShadow(int left, int top, int right, int bottom, uint shadow) {
	Graphics::ManagedSurface &page = getPage(_vramPage);
	page.frameRect(Common::Rect(left, top, right + 1, bottom + 1), _boxColor);

	for (uint i = 0; i < shadow; ++i) {
		++right;
		page.vLine(right, ++top, bottom, _boxColor);
		page.hLine(++left, ++bottom, right, _boxColor);
	}
}

// ICP host function 0xF6
// Keep a part of the screen, for a window drawn over it.
void XentarEngine::boxOpenWindow(int x, int y, int width, int height, int color) {
	if (_openWindows == kMaxWindows)
		return;

	Graphics::ManagedSurface &page = getPage(_vramPage);
	Common::Rect rect(x, y, x + width, y + height);
	rect.clip(Common::Rect(page.w, page.h));

	SavedArea &area = _savedAreas[_openWindows++];
	area.pos = Common::Point(rect.left, rect.top);
	area.surface.create(rect.width(), rect.height(), page.format);
	area.surface.blitFrom(page, rect, Common::Point());

	if (color != -1)
		boxFillRect(x, y, width, height, color);
}

// ICP host function 0xF7
// Remove the last window.
void XentarEngine::boxCloseWindow() {
	if (!_openWindows)
		return;

	SavedArea &area = _savedAreas[--_openWindows];
	getPage(_vramPage).blitFrom(area.surface, area.pos);
	area.surface.free();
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

// ICP host function 0x3E
void XentarEngine::txtPushCursor() {
	if (_textCursors.size() < kColorStackSize)
		_textCursors.push(_textCursor);
}

// ICP host function 0x3F
void XentarEngine::txtPopCursor() {
	if (!_textCursors.empty())
		_textCursor = _textCursors.pop();
}

// ICP host function 0xC4
void XentarEngine::txtPushColors() {
	if (_textColors.size() == kColorStackSize)
		return;

	_textColors.push(_textColor);
	_textBackgrounds.push(_textBackground);
}

// ICP host function 0xC5
void XentarEngine::txtPopColors() {
	if (_textColors.empty())
		return;

	_textColor = _textColors.pop();
	_textBackground = _textBackgrounds.pop();
}

/**
 * Load the font of the texts with a fixed width.
 *
 * The original uses the one of the PC, except with the double-byte languages. As we don't
 * have it, use the font of these languages, which looks the same. It isn't in the demo.
 */
void XentarEngine::txtLoadBiosFont() {
	Common::File file;
	if (!file.open("KXASC.VOL"))
		return;

	_biosFont.resize(SystemFont::kCharCount * SystemFont::kLineHeight);
	if (file.read(_biosFont.data(), _biosFont.size()) != _biosFont.size())
		_biosFont.clear();
}

// Use the font of the game
void XentarEngine::txtSetProportional() {
	_textStyle |= kTextProportional;
	_useBiosFont = false;
}

// ICP host function 0xB4.
// Undo txtSetProportional(). The font isn't the one of the game anymore
void XentarEngine::txtResetStyle() {
	if (!(_textStyle & kTextProportional))
		return;

	_textStyle &= ~kTextProportional;
	_useBiosFont = true;
}

// ICP host function 0xB5
void XentarEngine::txtSelectWindowFont() {
	// TODO: The width stays fixed with the double-byte languages
	if (!_windowFixedWidth)
		txtSetProportional();
}

// ICP host function 0x104
// Load another font of the messages, for the ending
void XentarEngine::fontLoadExtra(uint font) {
	Common::ScopedPtr<Common::SeekableReadStream> stream(_volumes.load(kVolDat, font + 2));
	if (stream)
		_extraFont.load(*stream);
}

// ICP host function 0x105
void XentarEngine::fontFreeExtra() {
	_useExtraFont = false;
	_extraFont.unload();
}

// ICP host function 0x108
void XentarEngine::fontUseExtra() {
	if (!_extraFont.isLoaded())
		return;

	_useExtraFont = true;
	txtSelectWindowFont();
}

// ICP host function 0x36.
// The cursor goes to the top left corner
void XentarEngine::txtSetWindow(int x, int y, int width, int height) {
	const Graphics::ManagedSurface &page = getPage(_vramPage);
	if (x < 0 || y < 0 || width < 0 || height < 0 || x + width > page.w || y + height > page.h)
		return;

	x &= ~7;
	_textWindow = Common::Rect(x, y, x + (width & ~7), y + height);
	_textCursor = Common::Point(x, y);
}

// ICP host function 0x2D.
// Clear the window
void XentarEngine::txtFormFeed() {
	_textCursor = Common::Point(_textWindow.left, _textWindow.top);
	boxFillRect(_textWindow.left, _textWindow.top, _textWindow.width(), _textWindow.height(), _textBackground);
}

/** Draw the background on a part of the line, from the cursor. */
void XentarEngine::txtClearRun(int width) {
	int x = _textCursor.x;
	// With a fixed width, the original draws whole bytes of the VRAM
	if (!(_textStyle & kTextProportional)) {
		x &= ~7;
		width &= ~7;
	}

	if (width > 0)
		boxFillRect(x, _textCursor.y, width, _useExtraFont ? (int)MessageFont::kLineHeight : (int)SystemFont::kLineHeight, _textBackground);
}

// ICP host function 0x3C
void XentarEngine::txtClearSpan(int width, bool keepCursor) {
	txtClearRun(width);
	if (!keepCursor)
		_textCursor.x += width;
}

// ICP host function 0x39
void XentarEngine::txtPuts(const Common::String &text) {
	// TODO: The control characters, the end of the line and the double-byte characters
	Graphics::ManagedSurface &page = getPage(_vramPage);
	if (_useExtraFont) {
		for (uint i = 0; i < text.size(); ++i)
			_textCursor.x += _extraFont.drawShadowedChar(text[i], page, _textCursor, _textStyle, _textColor, _textBackground, _textShadowColor);
		return;
	}

	const byte *glyphs = _useBiosFont && !_biosFont.empty() ? _biosFont.data() : nullptr;
	for (uint i = 0; i < text.size(); ++i)
		_textCursor.x += SystemFont::drawChar(text[i], page, _textCursor, _textStyle, _textColor, _textBackground, glyphs);
}

// ICP host function 0x3A
// Draw a text in a part of the line. The cursor goes to the end of this part.
void XentarEngine::txtPutsAligned(const Common::String &text, int width, uint align) {
	const int textWidth = _useExtraFont ? _extraFont.getTextWidth(text, _textStyle) : SystemFont::getTextWidth(text, _textStyle);
	const int space = width - textWidth;

	int before = 0;
	if (align & kAlignCenter)
		before = space >> 1;
	else if (align & kAlignRight)
		before = space;

	if (align & kAlignClear)
		txtClearRun(before);
	_textCursor.x += before;

	const int left = _textCursor.x;
	txtPuts(text);
	// The space after the last character doesn't count
	_textCursor.x = left + textWidth;

	if (align & kAlignClear)
		txtClearRun(space - before);
	_textCursor.x += space - before;
}

// ICP host function 0xB8.
// The symbols are double-byte characters
void XentarEngine::txtPutsSymbols(const Common::String &text) {
	for (uint i = 0; i + 1 < text.size(); i += 2) {
		const uint16 code = ((byte)text[i] << 8) | (byte)text[i + 1];
		_textCursor.x += SystemFont::drawSymbol(code, getPage(_vramPage), _textCursor, _textColor, _textBackground);
	}
}

// ICP host function 0xCE
// Draw a text of the engine.
uint XentarEngine::txtPrintSystem(uint message) {
	const Common::String text = _icpScript.getString(msgGetSystem(message));
	txtPuts(text);

	return SystemFont::getTextWidth(text, _textStyle);
}

/**
 * ICP host function 0x3D
 * Let the player edit a line of text. The first character typed replaces the whole text,
 * unless an edition key was used before.
 */
int XentarEngine::txtInputLine(const Common::Point &pos, uint16 text, uint maxLength, uint width) {
	// TODO: The double-byte characters
	const int kInsertCursorHeight = 2;

	Common::String line = _icpScript.getString(text);
	if (line.size() > maxLength)
		line.erase(maxLength);

	uint cursor = line.size();
	bool edited = false;
	int result = 1;

	// Only the clicks from now on count
	takeClicks(_leftClicks);
	takeClicks(_rightClicks);

	// Not in the original: some devices only have a keyboard on the screen
	_system->setFeatureState(OSystem::kFeatureVirtualKeyboard, true);

	do {
		int cursorX = pos.x;
		_textCursor = pos;
		txtPuts(line);
		if (_textCursor.x < pos.x + (int)width)
			boxFillRect(_textCursor.x, pos.y, pos.x + width - _textCursor.x, SystemFont::kLineHeight, _textBackground);
		for (uint i = 0; i < cursor; ++i)
			cursorX += SystemFont::getCharAdvance(line[i], _textStyle);

		// The cursor is as wide as the next character
		Common::Rect rect(cursorX, pos.y, cursorX, pos.y + SystemFont::kLineHeight);
		rect.right += SystemFont::getCharAdvance(cursor < line.size() ? line[cursor] : 0, _textStyle);
		if (_insertMode)
			rect.top = rect.bottom - kInsertCursorHeight;

		const Common::KeyState key = inputWaitKeyBlink(rect);

		// Ctrl and Alt together are the AltGr key
		const bool ctrl = key.hasFlags(Common::KBD_CTRL);
		if (key.hasFlags(Common::KBD_ALT))
			continue;

		if (!ctrl && key.ascii >= ' ' && key.ascii <= '~') {
			if (!edited) {
				line.clear();
				cursor = 0;
				edited = true;
			}

			if (cursor == maxLength)
				continue;

			if (cursor == line.size()) {
				line += (char)key.ascii;
			} else if (_insertMode && cursor + 1 < maxLength) {
				line.insertChar((char)key.ascii, cursor);
				// The last character is lost when the line is full
				if (line.size() > maxLength)
					line.deleteLastChar();
			} else {
				line.setChar((char)key.ascii, cursor);
			}
			++cursor;
			continue;
		}

		// These keys work with Ctrl too
		switch (key.keycode) {
		case Common::KEYCODE_RETURN:
		case Common::KEYCODE_KP_ENTER:
			result = 0;
			break;
		case Common::KEYCODE_ESCAPE:
			result = -1;
			break;
		case Common::KEYCODE_BACKSPACE:
			edited = true;
			if (cursor > 0)
				line.deleteChar(--cursor);
			break;
		default:
			if (!ctrl && inputEditKey(key, line, cursor))
				edited = true;
			break;
		}
	} while (result > 0);

	_system->setFeatureState(OSystem::kFeatureVirtualKeyboard, false);

	if (result == 0) {
		for (uint i = 0; i <= maxLength; ++i)
			_icpScript.setByte(text + i, i < line.size() ? line[i] : 0);
	}

	return result;
}

/**
 * Move the cursor in a line, or delete a part of it.
 *
 * @return false for another key
 */
bool XentarEngine::inputEditKey(const Common::KeyState &key, Common::String &line, uint &cursor) {
	const bool shift = key.hasFlags(Common::KBD_SHIFT);

	switch (key.keycode) {
	case Common::KEYCODE_UP:
	case Common::KEYCODE_KP8:
	case Common::KEYCODE_DOWN:
	case Common::KEYCODE_KP2:
		break;
	case Common::KEYCODE_LEFT:
	case Common::KEYCODE_KP4:
		if (shift)
			cursor = 0;
		else if (cursor > 0)
			--cursor;
		break;
	case Common::KEYCODE_RIGHT:
	case Common::KEYCODE_KP6:
		if (shift)
			cursor = line.size();
		else if (cursor < line.size())
			++cursor;
		break;
	case Common::KEYCODE_HOME:
	case Common::KEYCODE_KP7:
		// At the start, it goes to the end
		cursor = cursor ? 0 : line.size();
		break;
	case Common::KEYCODE_END:
	case Common::KEYCODE_KP1:
		cursor = line.size();
		break;
	case Common::KEYCODE_DELETE:
	case Common::KEYCODE_KP_PERIOD:
		if (cursor < line.size())
			line.erase(cursor, shift ? Common::String::npos : 1);
		break;
	case Common::KEYCODE_INSERT:
	case Common::KEYCODE_KP0:
		_insertMode = !_insertMode;
		break;
	default:
		return false;
	}

	return true;
}

/**
 * Draw a window with a text. It must be closed with boxCloseWindow().
 *
 * There is a line for each paragraph. It can start with these characters:
 * - ^ for a fixed width. It's also the line with the field where the player types
 * - } for the second color
 * - ~ for the third color. The line can't be selected
 *
 * What follows a tab is aligned to the right.
 *
 * @param x       position, or -1 to center the window
 * @param y       the same
 * @param text    paragraphs in the script memory, with a 0 after each and one more at the end
 * @param enabled mask of the lines that aren't grayed out
 * @param rects   where to store the rectangle of each line, for menuRun()
 * @param flags   see WindowFlag
 * @return mask of the lines that can be selected
 */
uint16 XentarEngine::msgwinLayout(int x, int y, uint16 text, uint16 enabled, uint16 rects, uint flags) {
	const int kLineHeight = 20;
	const int kBorder = 8;

	cursorHide();
	txtPushColors();
	pageSelect(kPageVram);

	int width = 0;
	uint count = 0;
	uint fieldLine = 0;
	Common::String fieldText;
	uint16 cur = text;
	do {
		txtSelectWindowFont();
		for (;; ++cur) {
			const byte c = _icpScript.getByte(cur);
			if (c == '^') {
				txtResetStyle();
				if (flags & (kWindowInput | kWindowMarker)) {
					fieldLine = count;
					fieldText = _icpScript.getString(cur + 1);
				}
			} else if (c != '}' && c != '~') {
				break;
			}
		}

		const Common::String line = _icpScript.getString(cur);
		if (line.contains('\t'))
			txtResetStyle();
		width = MAX<int>(width, SystemFont::getTextWidth(line, _textStyle));
		cur += line.size() + 1;
		++count;
	} while (_icpScript.getByte(cur));

	width = (width + 15) & ~7;
	const int height = count * kLineHeight + 2 * kBorder;

	const int maxY = _screen->h - height;
	if (y < 0)
		y = maxY / 2;
	else if (flags & kWindowAbove)
		y = MAX(y - height, 0);
	else
		y = MIN(y, maxY);

	if (x < 0)
		x = (_screen->w - width) / 2;
	x &= ~7;

	for (uint i = 0; i < count; ++i) {
		const uint16 rect = rects + i * 8;
		_icpScript.setWord(rect, x + kBorder);
		_icpScript.setWord(rect + 2, y + kBorder + i * kLineHeight);
		_icpScript.setWord(rect + 4, width);
		_icpScript.setWord(rect + 6, kLineHeight);
	}
	_icpScript.setWord(rects + count * 8, 0xFFFF);

	if (flags & (kWindowInput | kWindowMarker)) {
		txtResetStyle();
		_windowField = Common::Point(x + kBorder, y + kBorder + fieldLine * kLineHeight);
		_windowFieldWidth = 0;

		if (flags & kWindowInput) {
			// The field is made of the spaces of the line
			const char *field = fieldText.c_str();
			for (; *field && *field != ' '; ++field)
				_windowField.x += 8;
			for (; *field == ' '; ++field)
				_windowFieldWidth += 8;
		}
	}

	const int boxWidth = width + 2 * kBorder;
	const int kShadow = 4;
	boxOpenWindow(x, y, boxWidth + kShadow, height + kShadow, -1);
	boxFillRect(x, y, boxWidth, height, 7);
	_boxColor = 0;
	boxDrawFrameShadow(x, y, x + boxWidth - 1, y + height - 1, kShadow);
	txtSetFgBg(0, 7);

	uint16 selectable = 0;
	cur = text;
	for (uint i = 0; i < count; ++i) {
		const uint16 bit = 1 << i;
		selectable |= bit;

		_textCursor = Common::Point(x + kBorder, y + kBorder + i * kLineHeight);
		_textStyle &= ~kTextHalftone;
		txtSelectWindowFont();
		_textColor = 0;
		if (!(enabled & bit))
			_textStyle |= kTextHalftone;

		for (;; ++cur) {
			const byte c = _icpScript.getByte(cur);
			if (c == '^') {
				txtResetStyle();
			} else if (c == '}') {
				_textColor = 1;
			} else if (c == '~') {
				_textColor = 2;
				_textStyle &= ~kTextHalftone;
				selectable &= ~bit;
			} else {
				break;
			}
		}

		const Common::String line = _icpScript.getString(cur);
		const size_t tab = line.findFirstOf('\t');
		if (tab != Common::String::npos) {
			const Common::Point start = _textCursor;
			txtPutsAligned(line.substr(tab + 1), width, kAlignRight);
			_textCursor = start;
			txtPuts(line.substr(0, tab));
		} else {
			txtPuts(line);
		}
		cur += line.size() + 1;
	}

	_textStyle &= ~kTextHalftone;
	txtSelectWindowFont();
	txtPopColors();
	cursorRestore();

	return selectable;
}

} // End of namespace Xentar
