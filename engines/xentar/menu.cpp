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

#include "common/system.h"
#include "graphics/cursorman.h"

#include "xentar/xentar.h"

namespace Xentar {

/** The menus of the commands open above this line */
static const int kMenuBottomY = 358;

/** Type of a list of items without a title, see XentarEngine::menuItemList() */
static const uint kMenuNoTitle = 5;

// The mask and the colors of the mouse cursor, white or black, in the executable of the original
static const uint16 kCursorMask[] = {
	0xC000, 0xE000, 0xF000, 0xF800, 0xFC00, 0xFE00, 0xFF00, 0xFF80,
	0xFFC0, 0xFFC0, 0xFE00, 0xCF00, 0x0F00, 0x0780, 0x0000, 0x0000
};

static const uint16 kCursorImage[] = {
	0xC000, 0xA000, 0x9000, 0x8800, 0x8400, 0x8200, 0x8100, 0x8080,
	0x8040, 0x83C0, 0xB200, 0xC900, 0x0900, 0x0780, 0x0000, 0x0000
};

// ICP host function 0x4D
void XentarEngine::mouseShow() {
	if (CursorMan.isVisible())
		return;

	const byte kTransparent = 0xFF;
	byte cursor[16 * 16];
	for (uint y = 0; y < 16; ++y) {
		for (uint x = 0; x < 16; ++x) {
			const uint16 bit = 0x8000 >> x;
			cursor[y * 16 + x] = !(kCursorMask[y] & bit) ? kTransparent : (kCursorImage[y] & bit) ? 15 : 0;
		}
	}

	CursorMan.replaceCursor(cursor, 16, 16, 0, 0, kTransparent);
	CursorMan.showMouse(true);
}

// ICP host function 0x4C
void XentarEngine::mouseHide() {
	CursorMan.showMouse(false);
}

void XentarEngine::mouseSaveState() {
	_mouseStates = (_mouseStates << 1) | (CursorMan.isVisible() ? 1 : 0);
}

// ICP host function 0x4A
void XentarEngine::cursorHide() {
	mouseSaveState();
	mouseHide();
}

// ICP host function 0x4B
void XentarEngine::cursorRestore() {
	const bool visible = _mouseStates & 1;
	_mouseStates >>= 1;

	if (visible)
		mouseShow();
	else
		mouseHide();
}

/** Read a rectangle of the scripts: position, width and height. */
Common::Rect XentarEngine::getScriptRect(uint16 rects, int index) const {
	const uint16 rect = rects + index * 8;
	const int16 x = _icpScript.getWord(rect);
	const int16 y = _icpScript.getWord(rect + 2);

	return Common::Rect(x, y, x + (int16)_icpScript.getWord(rect + 4), y + (int16)_icpScript.getWord(rect + 6));
}

/** @return the index of the first rectangle with the point, or -1. The list ends with -1. */
int XentarEngine::rectFindInList(const Common::Point &pos, uint16 rects) const {
	for (int i = 0; _icpScript.getWord(rects + i * 8) != 0xFFFF; ++i) {
		if (getScriptRect(rects, i).contains(pos))
			return i;
	}

	return -1;
}

// ICP host function 0x4E. Move the mouse to the center of a rectangle, unless it's already inside
void XentarEngine::rectCenter(int index, uint16 rects) {
	const Common::Rect rect = getScriptRect(rects, index);
	if (rect.contains(_mousePos))
		return;

	_mousePos = Common::Point(rect.left + rect.width() / 2, rect.top + rect.height() / 2);
	_system->warpMouse(_mousePos.x, _mousePos.y);
}

bool XentarEngine::menuIsItemEnabled(uint16 mask, int item) const {
	if (item < 0)
		return false;

	const uint16 bits = _icpScript.getCommonWord(kCommonMenuEnabledItems);
	if (bits)
		return (_icpScript.getByte(bits + item / 8) & (0x80 >> (item & 7))) != 0;

	return item < 16 && (mask & (1 << item)) != 0;
}

int XentarEngine::menuGetSelection() const {
	return (int16)_icpScript.getCommonWord(kCommonMenuSelection);
}

/** @return the index of the lowest bit set, or -1 */
static int bitFindFirst(uint16 value) {
	for (int i = 0; i < 16; ++i) {
		if (value & (1 << i))
			return i;
	}

	return -1;
}

// ICP host functions 0x69 and 0x97. Draw the highlight, or remove it, as it's a XOR
void XentarEngine::menuDrawHighlight() {
	const byte kHighlightColor = 7;

	const int selection = menuGetSelection();
	if (selection < 0 || !menuIsItemEnabled(_menuHighlighted, selection))
		return;

	boxInvert(getScriptRect(_menuItems, selection), kHighlightColor);
}

// ICP host function 0x96. Does nothing when the item is disabled
void XentarEngine::menuSetSelection(int item) {
	if (item == menuGetSelection())
		return;
	if (item < 0 ? !(_menuFlags & kMenuNoSelection) : !menuIsItemEnabled(_menuEnabled, item))
		return;

	menuDrawHighlight();
	_icpScript.setCommonVariable(kCommonMenuSelection, item);
	if (item >= 0)
		rectCenter(item, _menuItems);
	menuDrawHighlight();
}

/**
 * Find the closest enabled item in the direction of an arrow.
 *
 * @param aligned only look at the items of the same row or column
 * @return -1 when there is none
 */
int XentarEngine::menuNextEnabled(byte direction, bool aligned) const {
	const int selection = menuGetSelection();
	const uint16 from = _menuItems + selection * 8;

	int found = -1;
	int minDistance = 0x7FFF;
	int minOffset = 0x7FFF;

	int item = 0;
	do {
		if (item == selection || !menuIsItemEnabled(_menuEnabled, item))
			continue;

		const uint16 to = _menuItems + item * 8;
		int distance = (int16)_icpScript.getWord(from) - (int16)_icpScript.getWord(to);
		int offset = (int16)_icpScript.getWord(from + 2) - (int16)_icpScript.getWord(to + 2);
		if (direction & (kKeyUp | kKeyDown))
			SWAP(distance, offset);
		if (direction & (kKeyDown | kKeyRight))
			distance = -distance;

		if (distance <= 0 || distance > minDistance)
			continue;

		offset = ABS(offset);
		if (aligned ? offset != 0 : offset > minOffset)
			continue;

		found = item;
		minDistance = distance;
		minOffset = offset;
	} while ((int16)_icpScript.getWord(_menuItems + ++item * 8) >= 0);

	return found;
}

int XentarEngine::menuMoveSelection(byte direction) const {
	const int item = menuNextEnabled(direction, true);
	return item >= 0 ? item : menuNextEnabled(direction, false);
}

/**
 * Let the player choose an item. The result is in kCommonMenuSelection.
 *
 * ICP host function 0x6A
 *
 * @param items       list of rectangles, which ends with -1
 * @param enabled     mask of the items that can be selected
 * @param highlighted mask of the ones with a highlight
 * @param first       first item selected, or -2 for the first one enabled
 * @return the last key, or a MenuClick value
 */
uint XentarEngine::menuRun(uint16 items, uint flags, uint16 enabled, uint16 highlighted, int first) {
	pageSelect(kPageVram);

	_menuHighlighted = highlighted & enabled;
	_menuEnabled = enabled;
	_menuFlags = flags;
	_menuItems = items;

	int count = 0;
	Common::Rect range = getScriptRect(items, 0);
	for (; _icpScript.getWord(items + count * 8) != 0xFFFF; ++count)
		range.extend(getScriptRect(items, count));

	if (!(flags & kMenuNoSelection))
		mouseSetRange(range);

	if (flags & kMenuPollOnce) {
		mouseSaveState();
		_icpScript.setCommonVariable(kCommonMenuSelection, first);
	} else {
		_icpScript.setCommonVariable(kCommonMenuSelection, 0xFFFF);
		if (first == -2)
			first = bitFindFirst(enabled);

		if (flags & kMenuNoFirstHighlight)
			_icpScript.setCommonVariable(kCommonMenuSelection, first);
		else
			menuSetSelection(first);
	}

	if (menuGetSelection() > count)
		_icpScript.setCommonVariable(kCommonMenuSelection, count);

	mouseShow();

	const int oldSelection = menuGetSelection();
	uint key = 0;
	do {
		gameIdle();
		if ((flags & kMenuLeaveOnChange) && menuGetSelection() != oldSelection)
			break;

		key = inputPollKey();

		bool select = false;
		bool cancel = false;
		const byte direction = key & kKeyArrows;
		if (direction) {
			bool move = false;
			if (direction == kKeyLeft || direction == kKeyRight)
				move = (flags & kMenuHorizontal) != 0;
			else if (direction == kKeyUp || direction == kKeyDown)
				move = (flags & kMenuVertical) != 0;

			if (move) {
				const int item = menuMoveSelection(direction);
				if (item >= 0)
					menuSetSelection(item);
			} else if (flags & kMenuOtherArrows) {
				break;
			}
		} else if (key & kKeySpace) {
			cancel = true;
		} else if (key & kKeyReturn) {
			select = true;
		} else if (takeClicks(_leftClicks)) {
			menuSetSelection(rectFindInList(_leftClickPos, items));
			key = kMenuLeftClick;
			select = true;
		} else if (takeClicks(_rightClicks)) {
			menuSetSelection(rectFindInList(_rightClickPos, items));
			key = kMenuRightClick;
			cancel = true;
		} else {
			menuSetSelection(rectFindInList(_mousePos, items));
		}

		if (cancel) {
			if (flags & kMenuCancel)
				break;
			select = (flags & kMenuCancelSelects) != 0;
		}

		if (select) {
			const int selection = menuGetSelection();
			if (((flags & kMenuNoSelection) && selection < 0) || menuIsItemEnabled(enabled, selection))
				break;
		}
	} while (!(flags & kMenuPollOnce) && !shouldQuit());

	mouseSetRange(Common::Rect(_screen->w, _screen->h));
	if (flags & kMenuPollOnce)
		cursorRestore();
	else
		mouseHide();

	return key;
}

/**
 * Let the player choose a line of the last window, and close it.
 *
 * ICP host function 0x9B
 *
 * @return the line, or -1 when the player cancels
 */
int XentarEngine::menuRunOpen(uint flags, uint16 enabled) {
	const Common::Point oldPos = _mousePos;
	const uint key = menuRun(IcpScript::getCommonPointer(kCommonWindowRects), flags, enabled, 0xFFFF, -2);

	_mousePos = oldPos;
	_system->warpMouse(_mousePos.x, _mousePos.y);
	boxCloseWindow();

	return (key & (kMenuRightClick | kKeySpace)) ? -1 : menuGetSelection();
}

/**
 * Copy the lines of a system message.
 *
 * ICP host function 0xBE
 *
 * @return the position after the last line, for the next ones
 */
uint16 XentarEngine::strAppendSystem(uint16 dst, uint message) {
	uint16 src = msgGetSystem(message);
	do {
		const Common::String line = _icpScript.getString(src);
		_icpScript.setString(dst, line);
		src += line.size() + 1;
		dst += line.size() + 1;
	} while (_icpScript.getByte(src));

	_icpScript.setByte(dst, 0);
	return dst;
}

/** Prepare a menu with system messages. The marked one has another color */
void XentarEngine::menuBuildFromTexts(uint first, uint last, uint step, int marked) {
	uint16 dst = IcpScript::getCommonPointer(kCommonMenuText);
	int item = 0;
	for (uint message = first; message <= last; message += step, ++item) {
		if (item == marked)
			_icpScript.setByte(dst++, '}');
		dst = strAppendSystem(dst, message);
	}

	_icpScript.setByte(dst, 0);
}

// ICP host function 0x9A. Open a window with the menu, above the commands
void XentarEngine::msgwinPrint(uint16 enabled) {
	msgwinLayout((int16)_icpScript.getCommonWord(kCommonMenuX), kMenuBottomY, IcpScript::getCommonPointer(kCommonMenuText),
		enabled, IcpScript::getCommonPointer(kCommonWindowRects), kWindowAbove);
}

/**
 * Let the player choose between system messages.
 *
 * ICP host function 0x91
 *
 * @param enabled mask of the ones that can be selected
 * @param marked  current one, or -1
 * @return the item, or -1 when the player cancels
 */
int XentarEngine::menuChoose(uint first, uint last, uint step, uint16 enabled, int marked) {
	menuBuildFromTexts(first, last, step, marked);
	msgwinPrint(enabled);

	return menuRunOpen(kMenuVertical | kMenuCancel, enabled);
}

/**
 * Let the player choose a digit, in the field of a system message.
 *
 * ICP host function 0x99
 *
 * @return the position of the digit, or -1 when the player cancels
 */
int XentarEngine::menuChooseColumn(uint message, uint count) {
	const uint16 rects = IcpScript::getCommonPointer(kCommonWindowRects);

	menuBuildFromTexts(message, message, 1, -1);
	msgwinLayout((int16)_icpScript.getCommonWord(kCommonMenuX), kMenuBottomY, IcpScript::getCommonPointer(kCommonMenuText),
		0xFFFF, rects, kWindowAbove | kWindowMarker);

	const uint16 height = _icpScript.getWord(rects + 6);
	for (uint i = 0; i < count; ++i) {
		const uint16 rect = rects + i * 8;
		_icpScript.setWord(rect, _windowField.x);
		_icpScript.setWord(rect + 2, _windowField.y);
		_icpScript.setWord(rect + 4, 8);
		_icpScript.setWord(rect + 6, height);
		_windowField.x += 16;
	}
	_icpScript.setWord(rects + count * 8, 0xFFFF);

	return menuRunOpen(kMenuHorizontal | kMenuCancel, 0xFFFF);
}

/**
 * Prepare a menu with the items of the player.
 *
 * @return mask of the lines that can be selected
 */
uint16 XentarEngine::menuBuildItems(uint first, uint last, uint16 shownFlags, uint16 enabledFlags, uint type, uint16 disabled) {
	const uint kItemSize = 8;

	uint16 dst = IcpScript::getCommonPointer(kCommonMenuText);
	uint line = 0;
	if (type != kMenuNoTitle) {
		dst = strAppendSystem(dst, 0x1482 + type);
		++line;
	}

	uint16 enabled = 0;
	for (uint i = first; i < last; ++i, disabled >>= 1) {
		const uint item = kCommonItems + i * kItemSize;
		const uint count = _icpScript.getCommonByte(kCommonItemCounts + i);
		if (!count || !(_icpScript.getCommonWord(item) & shownFlags))
			continue;

		Common::String text = Common::String::format("%-24s", _icpScript.getString(msgGetSystem(0x1388 + i)).c_str());
		if (type != kMenuNoTitle)
			text += Common::String::format("%+4i   %4u", _icpScript.getCommonByte(item + 3), _icpScript.getCommonByte(item + 2));
		else
			text += Common::String::format("%2u", count);
		_icpScript.setString(dst, text);
		dst += text.size() + 1;

		_icpScript.setByte(IcpScript::getCommonPointer(kCommonMenuItems + line), i);
		if ((_icpScript.getCommonWord(item) & enabledFlags) && !(disabled & 1))
			enabled |= 1 << line;
		++line;
	}

	_icpScript.setByte(dst, 0);
	return enabled;
}

/**
 * Let the player choose one of the items. The script finds its number in kCommonMenuItems.
 *
 * ICP host function 0x8A
 *
 * @param first        range of the items, without the last one
 * @param shownFlags   flags of the items to show
 * @param enabledFlags flags of the ones that can be selected
 * @param type         kind of equipment, for the title, or kMenuNoTitle
 * @param disabled     mask of the items that can't be selected
 * @return the line, or -1 when the player cancels
 */
int XentarEngine::menuItemList(uint first, uint last, uint16 shownFlags, uint16 enabledFlags, uint type, uint16 disabled) {
	const uint16 enabled = menuBuildItems(first, last, shownFlags, enabledFlags, type, disabled);

	// The columns need a fixed width
	_windowFixedWidth = true;
	txtResetStyle();
	msgwinPrint(enabled);
	_windowFixedWidth = false;

	return menuRunOpen(kMenuVertical | kMenuCancel, enabled);
}

} // End of namespace Xentar
