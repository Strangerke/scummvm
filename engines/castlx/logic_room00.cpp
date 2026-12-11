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

#include "castlx/castlx.h"

namespace Castlx {

void CastlxEngine::initRoom00() {
	debug("initRoom00");
	if (_ageChecked) {
		cleanEvents();
		eraseAllMessages();
		return;
	}

	_ageChecked = true;
	cleanEvents();
	++_displayMessageRect;

	displayInfoMessage(&_r00InfoAgeQuestion, 92, 250);
	_displayMessageRect = 0;

	// 0x18 = O, 0x15 = Y (addition), 0x31 = N
	for (;;) {
		waitRetrace();
		if (shouldQuit())
			return;
		if (_keyPressed[0x18] || _keyPressed[0x15]) {
			cleanEvents();
			eraseAllMessages();
			return;
		}
		if (_keyPressed[0x31])
			break;
	}

	displayInfoMessage(&_r00InfoTooYoung, 68, 200);
	cleanEvents();

	int endTime = _int8Counter3 + 750;
	_keycode = 0;
	while (!_keycode && _int8Counter3 <= endTime && !shouldQuit())
		waitRetrace();

	eraseAllMessages();
	handleExitRoom();
	fadeInPalette2();

	quitGame();
}

void CastlxEngine::hlInit() {
	int room = _defineArray[0]._value;
	warning("hlInit %d", room);
	switch (room) {
	case 0:
		initRoom00();
		return;
	case 100:
		if (!_byte2C0BC || !_activeSoundFl) {
			_word2C0A8 = 0;
			// the rest is part of a function
			handleExitRoom();
			sub1E033(1, 0, 0, _word2C0AA[_word2C0A8]);
			sub1E033(3, 0, 0x80, 0x2800);
			_byte2C0BE = 1;
			_byte2C0BC = 1;
		}
		_byte2C0F3 = 0;
		return;
	case 101:
		handleExitRoom();
		return;
	default:
		break;
	}

	_roomFileNumber = room;
	loadBackgroundAndSprites();
	
	switch (room) {
	case 1:
		initRoom01();
		break;
	case 2:
		initRoom02();
		break;
	case 3:
		initRoom03();
		break;
	case 4:
		initRoom04();
		break;
	case 5:
		initRoom05();
		break;
	case 6:
		initRoom06();
		break;
	case 7:
		initRoom07();
		break;
	case 8:
		initRoom08();
		break;
	case 9:
		initRoom09();
		break;
	case 10:
		initRoom10();
		break;
	case 11:
		initRoom11();
		break;
	case 12:
		initRoom12();
		break;
	case 13:
		initRoom13();
		break;
	default:
		error("Unexpected room %d", room);
	}
}

} // End of namespace Castlx
