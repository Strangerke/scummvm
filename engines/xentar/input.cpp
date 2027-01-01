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

enum ModifierKey {
	kModifierRightShift = 1,
	kModifierLeftShift = 2,
	kModifierCtrl = 4
};

/** Keys used by the game, with the values that the scripts get. The arrows are bits */
static const struct {
	Common::KeyCode keycode;
	byte value;
} kKeys[] = {
	{ Common::KEYCODE_UP, kKeyUp }, { Common::KEYCODE_KP8, kKeyUp },
	{ Common::KEYCODE_DOWN, kKeyDown }, { Common::KEYCODE_KP2, kKeyDown },
	{ Common::KEYCODE_LEFT, kKeyLeft }, { Common::KEYCODE_KP4, kKeyLeft },
	{ Common::KEYCODE_RIGHT, kKeyRight }, { Common::KEYCODE_KP6, kKeyRight },
	{ Common::KEYCODE_HOME, 0x05 }, { Common::KEYCODE_KP7, 0x05 },
	{ Common::KEYCODE_PAGEUP, 0x09 }, { Common::KEYCODE_KP9, 0x09 },
	{ Common::KEYCODE_END, 0x06 }, { Common::KEYCODE_KP1, 0x06 },
	{ Common::KEYCODE_PAGEDOWN, 0x0A }, { Common::KEYCODE_KP3, 0x0A },
	{ Common::KEYCODE_RETURN, kKeyReturn }, { Common::KEYCODE_KP_ENTER, kKeyReturn },
	{ Common::KEYCODE_SPACE, kKeySpace }, { Common::KEYCODE_INSERT, kKeySpace }, { Common::KEYCODE_KP0, kKeySpace },
	{ Common::KEYCODE_ESCAPE, 0x60 }, { Common::KEYCODE_DELETE, 0x60 }, { Common::KEYCODE_KP_PERIOD, 0x60 }
};

/** Size of the keyboard buffer of the BIOS, as limited by the original */
static const uint kMaxKeys = 13;

/** @return the index in kKeys, or its size when the game doesn't use the key */
static uint findKey(Common::KeyCode keycode) {
	uint key = 0;
	while (key < ARRAYSIZE(kKeys) && kKeys[key].keycode != keycode)
		++key;

	return key;
}

void XentarEngine::handleKey(const Common::KeyState &state, bool pressed) {
	// The original keeps the last code of the keyboard, which also sends one on release
	_keyboardUsed = true;

	byte modifier = 0;
	if (state.keycode == Common::KEYCODE_RSHIFT)
		modifier = kModifierRightShift;
	else if (state.keycode == Common::KEYCODE_LSHIFT)
		modifier = kModifierLeftShift;
	else if (state.keycode == Common::KEYCODE_LCTRL || state.keycode == Common::KEYCODE_RCTRL)
		modifier = kModifierCtrl;

	if (modifier) {
		_modifiers = pressed ? (_modifiers | modifier) : (_modifiers & ~modifier);
		return;
	}

	const uint key = findKey(state.keycode);
	if (key < ARRAYSIZE(kKeys)) {
		if (pressed)
			_heldKeys |= 1 << key;
		else
			_heldKeys &= ~(1 << key);
	}

	if (pressed && _keys.size() < kMaxKeys)
		_keys.push(state);
}

// The driver of the original keeps the cursor in the range. Here, only the position is limited
void XentarEngine::mouseSetPos(const Common::Point &pos) {
	_mousePos.x = CLIP<int16>(pos.x, _mouseRange.left, _mouseRange.right - 1);
	_mousePos.y = CLIP<int16>(pos.y, _mouseRange.top, _mouseRange.bottom - 1);
}

void XentarEngine::mouseSetRange(const Common::Rect &range) {
	_mouseRange = range;
	mouseSetPos(_mousePos);
}

void XentarEngine::pollEvents() {
	Common::Event event;
	while (_eventMan->pollEvent(event)) {
		switch (event.type) {
		case Common::EVENT_KEYDOWN:
		case Common::EVENT_KEYUP:
			handleKey(event.kbd, event.type == Common::EVENT_KEYDOWN);
			break;
		case Common::EVENT_MOUSEMOVE:
			mouseSetPos(event.mouse);
			break;
		case Common::EVENT_LBUTTONDOWN:
			mouseSetPos(event.mouse);
			_leftClickPos = _mousePos;
			break;
		case Common::EVENT_RBUTTONDOWN:
			mouseSetPos(event.mouse);
			_rightClickPos = _mousePos;
			break;
		case Common::EVENT_LBUTTONUP:
			++_leftClicks;
			break;
		case Common::EVENT_RBUTTONUP:
			++_rightClicks;
			break;
		case Common::EVENT_MBUTTONUP:
			++_middleClicks;
			break;
		default:
			break;
		}
	}
}

/**
 * Next key of the keyboard buffer.
 *
 * ICP host function 0x66
 *
 * @return its value, with 0x80 when Shift or Ctrl is held, or 0
 */
byte XentarEngine::inputPollKey() {
	gameIdle();

	byte value = 0;
	while (!_keys.empty()) {
		const uint key = findKey(_keys.pop().keycode);

		// A key that the game doesn't use gives nothing
		if (key >= ARRAYSIZE(kKeys))
			break;

		// The keys already released are skipped
		if (_heldKeys & (1 << key)) {
			value = kKeys[key].value;
			break;
		}
	}

	return _modifiers ? (value | 0x80) : value;
}

// ICP host function 0x65.
// Wait until no key is held
void XentarEngine::inputFlush() {
	while (inputPollKey() && !shouldQuit())
		waitVRetrace();

	_keys.clear();
	_keyboardUsed = false;
}

// ICP host functions 0x47 and 0x48
uint XentarEngine::takeClicks(uint &clicks) {
	const uint result = clicks;
	clicks = 0;
	return result;
}

// ICP host function 0x6F.
// Key, or else number of left clicks, or else of right clicks
uint XentarEngine::inputGet() {
	uint result = inputPollKey();
	if (!result)
		result = takeClicks(_leftClicks);
	if (!result)
		result = takeClicks(_rightClicks);

	return result;
}

// ICP host function 0x6D.
// Wait until there is no key and no click left
void XentarEngine::inputWaitRelease() {
	_keys.clear();
	while ((inputGet() & ~0x80) && !shouldQuit())
		waitVRetrace();
}

// ICP host function 0x6E.
// Wait for a new key or click
void XentarEngine::inputWaitAny() {
	inputWaitRelease();
	while (!inputGet() && !shouldQuit())
		waitVRetrace();
}

// ICP host function 0x6C
// Get the character of the next key, or 0
byte XentarEngine::inputPollChar() {
	return _keys.empty() ? 0 : (_keys.pop().ascii & 0xFF);
}

// ICP host function 0x6B
// Wait for a key or a click, but not more than a number of tenths of a second. Give 0 when nothing happened
uint XentarEngine::inputWaitTimeout(uint duration) {
	const uint32 start = _system->getMillis();
	takeClicks(_leftClicks);
	inputFlush();

	while (_system->getMillis() - start < duration * 100 && !shouldQuit()) {
		gameIdle();

		uint result = takeClicks(_leftClicks);
		if (!result)
			result = inputPollChar();
		if (result)
			return result;
	}

	return 0;
}

/**
 * Wait for a key or a click while a text is edited. The left button is the same as Return,
 * and the right one as Escape.
 *
 * @param cursor area that blinks
 */
Common::KeyState XentarEngine::inputWaitKeyBlink(const Common::Rect &cursor) {
	const uint kBlinkDelay = 500;
	const byte kCursorColor = 15;

	uint32 start = _system->getMillis();
	bool visible = true;
	boxInvert(cursor, kCursorColor);

	Common::KeyState key(Common::KEYCODE_ESCAPE);
	while (!shouldQuit()) {
		idle();

		if (!_keys.empty()) {
			key = _keys.pop();
			break;
		}
		if (takeClicks(_leftClicks)) {
			key.keycode = Common::KEYCODE_RETURN;
			break;
		}
		if (takeClicks(_rightClicks))
			break;

		if (_system->getMillis() - start >= kBlinkDelay) {
			start = _system->getMillis();
			visible = !visible;
			boxInvert(cursor, kCursorColor);
		}
	}

	if (visible)
		boxInvert(cursor, kCursorColor);

	return key;
}

// ICP host function 0x68.
// The game is paused while the right Shift key is held
void XentarEngine::gameIdle() {
	idle();

	while ((_modifiers & kModifierRightShift) && !shouldQuit())
		idle();
}

} // End of namespace Xentar
