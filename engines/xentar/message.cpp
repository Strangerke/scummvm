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

#include "common/ptr.h"
#include "common/stream.h"
#include "common/system.h"
#include "common/textconsole.h"

#include "xentar/font.h"
#include "xentar/xentar.h"

namespace Xentar {

/** Color of the messages. Only this bit of the pixels is changed when they appear */
static const byte kMessageColor = 8;

/** Color for each speaker, in the format of the palettes */
static const uint16 kSpeakerColors[] = {
	0x0FFF, 0x066F, 0x07F4, 0x02ED, 0x0E44, 0x0E2F, 0x0EE5, 0x0EEE
};

/** Where the messages are shown, when there is no map: 4 lines below the picture */
static const Common::Rect kMessageRect(40, 312, 600, 392);

/** Added after the name of the speaker */
static const char *const kSpeakerSuffix = " . . . .";

/**
 * Add a part of a message, up to its end or to a character.
 *
 * @return the position after the character, or on the final 0
 */
const char *XentarEngine::msgAddText(Common::String &dst, const char *src, char last) {
	// TODO: The double-byte characters of the other languages
	while (*src && *src != last) {
		if (*src == '@' && src[1] && src[2]) {
			msgAddName(dst, src + 1, true);
			src += 3;
		} else {
			dst += *src++;
		}
	}

	return *src ? src + 1 : src;
}

/** Add the name of a character of the game, from its 2-letter code. */
void XentarEngine::msgAddName(Common::String &dst, const char *code, bool keepPrefix) {
	static const struct {
		char code[3];
		uint16 name;
	} kNames[] = {
		{ "DM", 0x046A },
		{ "RF", 0x04A2 },
		{ "LN", 0x04DA },
		{ "SS", 0x0D7E }
	};

	for (uint i = 0; i < ARRAYSIZE(kNames); ++i) {
		if (code[0] == kNames[i].code[0] && code[1] == kNames[i].code[1]) {
			dst += _icpScript.getCommonString(kNames[i].name);
			return;
		}
	}

	// TODO: The codes R1 and L1
	if (keepPrefix)
		dst += '@';
	dst += code[0];
	dst += code[1];
}

/**
 * Get the paragraphs of a message.
 *
 * It can start with [n:name], where n is the number of the speaker. The name is
 * then a paragraph of its own.
 */
void XentarEngine::msgFormat(TextBank &texts, uint message, Common::StringArray &paragraphs) {
	Common::Array<char> data;
	texts.getText(message, data);
	const char *src = data.data();

	_icpScript.setCommonVariable(kCommonSpeaker, 0x16);

	if (*src == '[') {
		++src;
		if (*src && src[1] == ':') {
			byte speaker = *src - '0';
			if (speaker > 0x11)
				speaker -= 7;
			_icpScript.setCommonVariable(kCommonSpeaker, speaker);
			src += 2;
		}

		if (*src && (src[1] == '#' || src[1] == '!')) {
			// TODO: Play a sound effect with the message
			src += 2;
		}

		if (*src == ']') {
			++src;
		} else {
			// TODO: The portrait of the speaker, only shown on the map. A + before the name hides it
			if (*src == '+')
				++src;

			Common::String name;
			if (*src && src[1] && src[2] == ']') {
				msgAddName(name, src, false);
				src += 3;
			} else {
				src = msgAddText(name, src, ']');
			}
			paragraphs.push_back(name + kSpeakerSuffix);

			while (*src == ' ' || *src == '\t')
				++src;
		}
	}

	do {
		Common::String paragraph;
		src = msgAddText(paragraph, src, '\0') + 1;
		if (paragraph.empty() && !paragraphs.empty())
			break;	// there is only a name
		paragraphs.push_back(paragraph);
	} while (*src);
}

/**
 * Get a message of the engine, in a buffer that the scripts can read. Each paragraph
 * ends with a 0, and there is one more after the last one.
 *
 * ICP host function 0x88
 *
 * @return a near pointer
 */
uint16 XentarEngine::msgGetSystem(uint message) {
	const uint kBufferSize = 0x100;

	Common::StringArray paragraphs;
	msgFormat(_systemTexts, message, paragraphs);

	const uint16 buffer = IcpScript::getCommonPointer(kCommonSystemText);
	uint pos = 0;
	for (uint i = 0; i < paragraphs.size(); ++i) {
		// The original doesn't check this
		if (pos + paragraphs[i].size() + 2 > kBufferSize)
			error("XentarEngine::msgGetSystem: The message %u is too long", message);

		for (uint j = 0; j <= paragraphs[i].size(); ++j)
			_icpScript.setByte(buffer + pos++, paragraphs[i].c_str()[j]);
	}
	_icpScript.setByte(buffer + pos, 0);

	return buffer;
}

// ICP host function 0x94. Show a message in a window, and wait for the player
void XentarEngine::msgShowWait(uint message) {
	txtPushColors();
	msgwinLayout(-1, -1, msgGetSystem(message), 0xFFFF, IcpScript::getCommonPointer(kCommonWindowRects), 0);
	inputWaitAny();
	boxCloseWindow();
	txtPopColors();
}

/**
 * Open a window where the player types a text, and close it at the end.
 *
 * ICP host function 0x93
 *
 * @param message system message, with a field: ^[     ]
 * @param text    first value of the field, then what the player typed
 * @return 0, or -1 when the player cancels
 */
int XentarEngine::msgInputString(int x, int y, uint message, uint16 text, uint maxLength) {
	txtPushColors();

	msgwinLayout(x, y, msgGetSystem(message), 0xFFFF, IcpScript::getCommonPointer(kCommonWindowRects), kWindowInput);
	txtSetFgBg(0, 7);

	const int result = txtInputLine(_windowField, text, maxLength, _windowFieldWidth);

	boxCloseWindow();
	txtPopColors();

	return result;
}

// ICP host function 0xDC. The first letter becomes a capital, and the others don't stay so
void XentarEngine::strCapitalize(uint16 text) {
	byte c = _icpScript.getByte(text);
	if (!c)
		return;
	if (c >= 'a' && c <= 'z')
		_icpScript.setByte(text, c - 'a' + 'A');

	while ((c = _icpScript.getByte(++text)) != 0) {
		if (c >= 'A' && c <= 'Z')
			_icpScript.setByte(text, c - 'A' + 'a');
	}
}

/** Show the color of the speaker, and start the animation of its mouth. */
void XentarEngine::msgStartSpeaker() {
	const uint16 speaker = _icpScript.getCommonWord(kCommonSpeaker);
	uint16 slot = _icpScript.getCommonWord(kCommonForcedSpeaker);
	if (!slot)
		slot = speaker & 7;

	_icpScript.setCommonVariable(kCommonSpeakerSlot, slot);

	const uint16 color = kSpeakerColors[slot & 7];
	_gph.setShownColor(kMessageColor, color);
	setColor(kMessageColor, color);

	if (speaker < 8)
		_anims.start(slot);
}

/** Make the lines of a text appear, each one from the bottom to the top. */
void XentarEngine::msgEffectWipe(const Graphics::ManagedSurface &text) {
	for (int count = 1; count <= MessageFont::kLineHeight; ++count) {
		waitVRetrace();

		for (int y = 0; y < kMessageRect.height(); ++y) {
			const int row = y % MessageFont::kLineHeight - (MessageFont::kLineHeight - count);
			if (row < 0)
				continue;

			const byte *src = (const byte *)text.getBasePtr(0, y - y % MessageFont::kLineHeight + row);
			byte *dst = (byte *)_screen->getBasePtr(kMessageRect.left, kMessageRect.top + y);
			for (int x = 0; x < kMessageRect.width(); ++x)
				dst[x] = (dst[x] & ~kMessageColor) | src[x];
		}

		_screen->addDirtyRect(kMessageRect);
	}
}

/** Make the lines disappear to the bottom. */
void XentarEngine::msgEffectClear() {
	for (int count = 0; count < MessageFont::kLineHeight; ++count) {
		waitVRetrace();

		for (int y = kMessageRect.height() - 1; y >= 0; --y) {
			byte *dst = (byte *)_screen->getBasePtr(kMessageRect.left, kMessageRect.top + y);
			if (y % MessageFont::kLineHeight)
				memcpy(dst, dst - _screen->pitch, kMessageRect.width());
			else
				memset(dst, 0, kMessageRect.width());
		}

		_screen->addDirtyRect(kMessageRect);
	}
}

/** Show a message, for the duration in kCommonMessageDuration. */
void XentarEngine::msgShow(uint message, const MessageFont &font) {
	txtSetFgBg(kMessageColor, 0);
	// It stays for the texts drawn after the message, such as the title menu
	txtSetProportional();

	Common::StringArray paragraphs;
	msgFormat(_scriptTexts, message, paragraphs);
	if (paragraphs.size() == 1 && paragraphs[0].empty())
		return;

	// TODO: The messages with more than 4 lines. The original can scroll up to 11
	Graphics::ManagedSurface text(kMessageRect.width(), 11 * MessageFont::kLineHeight,
		Graphics::PixelFormat::createFormatCLUT8());
	int y = 0;
	for (uint i = 0; i < paragraphs.size(); ++i) {
		const char *cur = paragraphs[i].c_str();
		do {
			if (y < text.h)
				font.drawLine(cur, *text.surfacePtr(), y, kMessageColor);
			else
				break;
			y += MessageFont::kLineHeight;
		} while (*cur);
	}

	// TODO: Play the voice. The message then stays until its end
	pageSelect(kPageVram);
	msgStartSpeaker();
	msgEffectWipe(text);
	inputWaitRelease();

	const uint32 start = _system->getMillis();
	const uint duration = _icpScript.getCommonWord(kCommonMessageDuration);
	while (_system->getMillis() - start < duration && !shouldQuit()) {
		gameIdle();
		_anims.update();
	}

	_anims.playWait(_icpScript.getCommonWord(kCommonSpeakerSlot));
	msgEffectClear();
	gameIdle();
}

/**
 * Show messages, one after the other.
 *
 * @return false when they can't be shown yet
 */
bool XentarEngine::msgSayRange(uint first, uint last) {
	// TODO: The messages of the map, and the ones that wait for the player instead of having a duration
	if (isAnimPaused() || !_icpScript.getCommonWord(kCommonMessageDuration))
		return false;

	Common::ScopedPtr<Common::SeekableReadStream> stream(_volumes.load(kVolDat, _icpScript.getCommonWord(kCommonMessageFont) + 2));
	if (!stream)
		return false;

	MessageFont font;
	font.load(*stream);

	inputWaitRelease();
	for (uint i = first; i <= last && !shouldQuit(); i += _icpScript.getCommonWord(kCommonMessageStep))
		msgShow(i, font);

	return true;
}

} // End of namespace Xentar
