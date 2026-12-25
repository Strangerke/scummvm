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
	{ Common::KEYCODE_UP, 0x01 }, { Common::KEYCODE_KP8, 0x01 },
	{ Common::KEYCODE_DOWN, 0x02 }, { Common::KEYCODE_KP2, 0x02 },
	{ Common::KEYCODE_LEFT, 0x04 }, { Common::KEYCODE_KP4, 0x04 },
	{ Common::KEYCODE_RIGHT, 0x08 }, { Common::KEYCODE_KP6, 0x08 },
	{ Common::KEYCODE_HOME, 0x05 }, { Common::KEYCODE_KP7, 0x05 },
	{ Common::KEYCODE_PAGEUP, 0x09 }, { Common::KEYCODE_KP9, 0x09 },
	{ Common::KEYCODE_END, 0x06 }, { Common::KEYCODE_KP1, 0x06 },
	{ Common::KEYCODE_PAGEDOWN, 0x0A }, { Common::KEYCODE_KP3, 0x0A },
	{ Common::KEYCODE_RETURN, 0x10 }, { Common::KEYCODE_KP_ENTER, 0x10 },
	{ Common::KEYCODE_SPACE, 0x20 }, { Common::KEYCODE_INSERT, 0x20 }, { Common::KEYCODE_KP0, 0x20 },
	{ Common::KEYCODE_ESCAPE, 0x60 }, { Common::KEYCODE_DELETE, 0x60 }, { Common::KEYCODE_KP_PERIOD, 0x60 }
};

/** Size of the keyboard buffer of the BIOS, as limited by the original */
static const uint kMaxKeys = 13;

void XentarEngine::handleKey(Common::KeyCode keycode, bool pressed) {
	// The original keeps the last code of the keyboard, which also sends one on release
	_keyboardUsed = true;

	byte modifier = 0;
	if (keycode == Common::KEYCODE_RSHIFT)
		modifier = kModifierRightShift;
	else if (keycode == Common::KEYCODE_LSHIFT)
		modifier = kModifierLeftShift;
	else if (keycode == Common::KEYCODE_LCTRL || keycode == Common::KEYCODE_RCTRL)
		modifier = kModifierCtrl;

	if (modifier) {
		_modifiers = pressed ? (_modifiers | modifier) : (_modifiers & ~modifier);
		return;
	}

	uint key = 0;
	while (key < ARRAYSIZE(kKeys) && kKeys[key].keycode != keycode)
		++key;

	if (key < ARRAYSIZE(kKeys)) {
		if (pressed)
			_heldKeys |= 1 << key;
		else
			_heldKeys &= ~(1 << key);
	}

	if (pressed && _keys.size() < kMaxKeys)
		_keys.push(key);
}

void XentarEngine::pollEvents() {
	Common::Event event;
	while (_eventMan->pollEvent(event)) {
		switch (event.type) {
		case Common::EVENT_KEYDOWN:
		case Common::EVENT_KEYUP:
			handleKey(event.kbd.keycode, event.type == Common::EVENT_KEYDOWN);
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
		const uint key = _keys.pop();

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

// ICP host function 0x65. Wait until no key is held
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

// ICP host function 0x6F. Key, or else number of left clicks, or else of right clicks
uint XentarEngine::inputGet() {
	uint result = inputPollKey();
	if (!result)
		result = takeClicks(_leftClicks);
	if (!result)
		result = takeClicks(_rightClicks);

	return result;
}

// ICP host function 0x6D. Wait until there is no key and no click left
void XentarEngine::inputWaitRelease() {
	_keys.clear();
	while ((inputGet() & ~0x80) && !shouldQuit())
		waitVRetrace();
}

// ICP host function 0x68. The game is paused while the right Shift key is held
void XentarEngine::gameIdle() {
	idle();

	while ((_modifiers & kModifierRightShift) && !shouldQuit())
		idle();
}

} // End of namespace Xentar
