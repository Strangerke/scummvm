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

// The mask and the colors of the mouse cursor, white or black, in the executable of the original
static const uint16 kCursorMask[] = {
	0xC000, 0xE000, 0xF000, 0xF800, 0xFC00, 0xFE00, 0xFF00, 0xFF80,
	0xFFC0, 0xFFC0, 0xFE00, 0xCF00, 0x0F00, 0x0780, 0x0000, 0x0000
};

static const uint16 kCursorImage[] = {
	0xC000, 0xA000, 0x9000, 0x8800, 0x8400, 0x8200, 0x8100, 0x8080,
	0x8040, 0x83C0, 0xB200, 0xC900, 0x0900, 0x0780, 0x0000, 0x0000
};

enum MenuFlag {
	kMenuHorizontal = 0x01,		///< the left and right arrows move the selection
	kMenuVertical = 0x02,		///< the same for the up and down ones
	kMenuCancel = 0x04,			///< Escape, Space and the right button leave the menu
	kMenuCancelSelects = 0x08,	///< they select like Return
	kMenuOtherArrows = 0x10,	///< the arrows that don't move the selection leave the menu
	kMenuNoSelection = 0x20,	///< there can be no item selected
	kMenuPollOnce = 0x40,		///< don't wait
	kMenuLeaveOnChange = 0x80,
	kMenuNoFirstHighlight = 0x100
};

/** Values returned by menuRun() when a mouse button was used */
enum MenuClick {
	kMenuLeftClick = 0x100,
	kMenuRightClick = 0x200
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

	Graphics::ManagedSurface &page = getPage(_vramPage);
	Common::Rect rect = getScriptRect(_menuItems, selection);
	rect.clip(Common::Rect(page.w, page.h));

	for (int y = rect.top; y < rect.bottom; ++y) {
		byte *pixels = (byte *)page.getBasePtr(rect.left, y);
		for (int x = 0; x < rect.width(); ++x)
			pixels[x] ^= kHighlightColor;
	}

	page.addDirtyRect(rect);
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

} // End of namespace Xentar
