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

static const byte kMessageColor = 8;

static const uint16 kSpeakerColors[] = {
	0x0FFF, 0x066F, 0x07F4, 0x02ED, 0x0E44, 0x0E2F, 0x0EE5, 0x0EEE
};

static const Common::Rect kMessageRect(40, 312, 600, 392);
static const Common::Rect kPortraitTextRect(216, 72, 552, 172);
static const Common::Rect kPlainTextRect(152, 72, 488, 172);

static const uint16 kMessageArrows[] = { 608, 312, 16, 16, 608, 376, 16, 16, 0xFFFF };
static const uint16 kPortraitArrows[] = { 562, 62, 8, 16, 562, 168, 8, 16, 0xFFFF };
static const uint16 kPlainArrows[] = { 500, 62, 8, 16, 500, 168, 8, 16, 0xFFFF };

/** Which arrows can be used */
enum {
	kArrowUp = 1,
	kArrowDown = 2
};

enum {
	kWaitForSound = 0x8000	// in kCommonMessageSound
};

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

/**
 * Add the name of a character of the game, from its 2-letter code.
 *
 * @return its portrait, or 0
 */
uint XentarEngine::msgAddName(Common::String &dst, const char *code, bool keepPrefix) {
	static const struct {
		char code[3];
		uint16 name;
		byte portrait;
	} kNames[] = {
		{ "DM", 0x046A, 0x24 },
		{ "RF", 0x04A2, 0x11 },
		{ "LN", 0x04DA, 0x0A },
		{ "SS", kCommonFormattedText, 0 }
	};

	for (uint i = 0; i < ARRAYSIZE(kNames); ++i) {
		if (code[0] == kNames[i].code[0] && code[1] == kNames[i].code[1]) {
			dst += _icpScript.getCommonString(kNames[i].name);
			return kNames[i].portrait;
		}
	}

	// The first two letters of the names of Rolf and Luna
	if ((code[0] == 'R' || code[0] == 'L') && code[1] == '1') {
		const Common::String name = _icpScript.getCommonString(code[0] == 'R' ? 0x04A2 : 0x04DA);
		dst += name.substr(0, 2);
		return 0;
	}

	if (keepPrefix)
		dst += '@';
	dst += code[0];
	dst += code[1];
	return 0;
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
	_icpScript.setCommonVariable(kCommonMessagePortrait, 0xFFFF);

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
			uint16 sound = _icpScript.getCommonWord(kCommonMessageSounds + (src[0] - '1') * 2);
			if (src[1] == '#')
				sound |= kWaitForSound;
			_icpScript.setCommonVariable(kCommonMessageSound, sound);
			src += 2;
		}

		if (*src == ']') {
			++src;
		} else {
			// A + before the name hides the portrait, except for the characters with a code
			uint portrait = 0;
			if (*src == '+') {
				portrait = 0xFFFF;
				++src;
			}

			Common::String name;
			if (*src && src[1] && src[2] == ']') {
				portrait = msgAddName(name, src, false);
				src += 3;
			} else {
				src = msgAddText(name, src, ']');
			}
			_icpScript.setCommonVariable(kCommonMessagePortrait, portrait);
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

	_icpScript.setCommonVariable(kCommonParagraphCount, paragraphs.size());
}

/**
 * Get a message, in a buffer that the scripts can read. Each paragraph ends with a 0,
 * and there is one more after the last one.
 *
 * @return a near pointer
 */
uint16 XentarEngine::msgGetText(TextBank &texts, uint message, uint16 variable, uint size) {
	Common::StringArray paragraphs;
	msgFormat(texts, message, paragraphs);

	const uint16 buffer = IcpScript::getCommonPointer(variable);
	uint pos = 0;
	for (uint i = 0; i < paragraphs.size(); ++i) {
		// The original doesn't check this
		if (pos + paragraphs[i].size() + 2 > size)
			error("XentarEngine::msgGetText: The message %u is too long", message);

		for (uint j = 0; j <= paragraphs[i].size(); ++j)
			_icpScript.setByte(buffer + pos++, paragraphs[i].c_str()[j]);
	}
	_icpScript.setByte(buffer + pos, 0);

	return buffer;
}

// ICP host function 0x88
// Get a message of the engine
uint16 XentarEngine::msgGetSystem(uint message) {
	return msgGetText(_systemTexts, message, kCommonSystemText, 0x100);
}

// ICP host function 0x89
// Get a message of the current script
uint16 XentarEngine::msgGetScene(uint message) {
	return msgGetText(_scriptTexts, message, kCommonSceneText, 0x200);
}

// ICP host function 0x94.
// Show a message in a window, and wait for the player
void XentarEngine::msgShowWait(uint message) {
	txtPushColors();
	msgwinLayout(-1, -1, msgGetSystem(message), 0xFFFF, IcpScript::getCommonPointer(kCommonWindowRects), 0);
	inputWaitAny();
	boxCloseWindow();
	txtPopColors();
}

/**
 * ICP host function 0x95
 * Ask a question in a window.
 *
 * @param message system message, with a line for each answer
 * @param enabled mask of the lines that can be selected
 * @return the answer, from 0, or -1 when the player cancels
 */
int XentarEngine::msgAsk(uint message, uint16 enabled) {
	const uint16 selectable = msgwinLayout(-1, -1, msgGetSystem(message), enabled, IcpScript::getCommonPointer(kCommonWindowRects), 0);

	const int line = menuRunOpen(kMenuVertical | kMenuCancel, enabled & selectable);
	if (line < 0)
		return -1;

	// The lines before the answers are the question
	int first = 0;
	while (first < 16 && !(selectable & (1 << first)))
		++first;

	return line < first ? -1 : line - first;
}

/**
 * ICP host function 0x93
 * Open a window where the player types a text, and close it at the end.
 *
 * @param message system message, with a field: ^[     ]
 * @param text    first value of the field, then what the player typed
 * @return 0, or -1 when the player cancels
 */
int XentarEngine::msgInputString(int x, int y, uint message, uint16 text, uint maxLength) {
	const uint kMessageFileName = 0x155E;

	// Not in the original: suggest a name for the first saved game of a new game
	if (message == kMessageFileName && !_icpScript.getByte(text))
		_icpScript.setString(text, saveGetFreeName());

	txtPushColors();

	msgwinLayout(x, y, msgGetSystem(message), 0xFFFF, IcpScript::getCommonPointer(kCommonWindowRects), kWindowInput);
	txtSetFgBg(0, 7);

	const int result = txtInputLine(_windowField, text, maxLength, _windowFieldWidth);

	boxCloseWindow();
	txtPopColors();

	return result;
}

// ICP host function 0xDC.
// The first letter becomes a capital, and the others don't stay so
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

	if (!isAnimPaused() && speaker < 8)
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

/**
 * Draw the frame of the messages of the map in the hidden page, when it isn't already there.
 *
 * @param portrait 0 when there is none
 */
void XentarEngine::msgDrawFrame(int portrait) {
	const uint kFirstPortrait = 0x14D;
	const uint kPortraitFrame = 0x17C;
	const uint kPlainFrame = 0x17D;
	const byte kPlainShown = 1;
	const byte kPortraitShown = 2;

	if (portrait) {
		if (!(_icpScript.getCommonByte(kCommonMessageFlags) & kPortraitShown) || portrait != _shownPortrait) {
			_shownPortrait = portrait;
			picDraw(kPortraitFrame, kPaletteIgnore);

			// The part of the screen to show later is the whole frame
			const uint16 xBytes = _icpScript.getCommonWord(kCommonViewXBytes);
			const uint16 y = _icpScript.getCommonWord(kCommonViewY);
			const uint16 widthBytes = _icpScript.getCommonWord(kCommonViewWidthBytes);
			const uint16 height = _icpScript.getCommonWord(kCommonViewHeight);
			picDraw(kFirstPortrait + portrait, kPaletteIgnore);
			_icpScript.setCommonVariable(kCommonViewXBytes, xBytes);
			_icpScript.setCommonVariable(kCommonViewY, y);
			_icpScript.setCommonVariable(kCommonViewWidthBytes, widthBytes);
			_icpScript.setCommonVariable(kCommonViewHeight, height);
		}
		_icpScript.setCommonByte(kCommonMessageFlags, _icpScript.getCommonByte(kCommonMessageFlags) | kPortraitShown);
	} else {
		if (_icpScript.getCommonByte(kCommonMessageFlags) & kPortraitShown) {
			// This frame is smaller: remove the other one first
			screenUpdate();
			pageSelect(kPageHidden);
		}
		if (!(_icpScript.getCommonByte(kCommonMessageFlags) & kPlainShown))
			picDraw(kPlainFrame, kPaletteIgnore);
		_icpScript.setCommonByte(kCommonMessageFlags, _icpScript.getCommonByte(kCommonMessageFlags) | kPlainShown);
	}

	setDirtyFlags(kDirtyObjects);
}

/**
 * Draw or erase the arrows of a message.
 *
 * @param arrows  near pointer to their rectangles
 * @param enabled see kArrowUp
 */
void XentarEngine::msgDrawArrows(uint16 arrows, uint enabled, bool window) {
	if (!window) {
		statusSetTextColors();
		_textCursor = getScriptRect(arrows, 0).origin();
		txtPutsSymbols((enabled & kArrowUp) ? "\xEB\xA9" : "\xEB\xAB");
		_textCursor = getScriptRect(arrows, 1).origin();
		txtPutsSymbols((enabled & kArrowDown) ? "\xEB\xAA" : "\xEB\xAB");
		return;
	}

	txtSetFgBg(7, 1);
	_useExtraFont = false;
	txtSetProportional();
	for (int i = 0; i < 2; ++i) {
		_textCursor = getScriptRect(arrows, i).origin();
		if (enabled & (kArrowUp << i))
			txtPuts(i ? "\x1F" : "\x1E");
		else
			txtClearSpan(8, true);
	}
	txtResetStyle();
	fontUseExtra();
	statusSetTextColors();
}

/** Scroll a message by one line, down or up. */
void XentarEngine::msgScroll(const Graphics::ManagedSurface &text, const Common::Rect &rect, uint &line, int step) {
	const int top = line * MessageFont::kLineHeight;
	for (int i = 1; i <= MessageFont::kLineHeight; ++i) {
		// The original waits for two frames
		waitVRetrace();
		waitVRetrace();

		const int y = top + i * step;
		_screen->blitFrom(text, Common::Rect(0, y, rect.width(), y + rect.height()), rect.origin());
	}

	line += step;
}

// Play the sound effect of a message, or its voice.
MessageSound XentarEngine::msgPlaySound(uint message) {
	const uint16 sound = _icpScript.getCommonWord(kCommonMessageSound);
	if (sound && !(sound & kWaitForSound))
		return soundPlayEffect(sound) ? kMessageSoundEffect : kMessageSoundNone;

	if (sound) {
		soundPlayEffect(sound & ~kWaitForSound);
		soundWait();
	}
	return soundPlayVoice(message) ? kMessageSoundVoice : kMessageSoundNone;
}

/**
 * Draw the text of a message in a buffer, show it, and wait for the player, for the duration in
 * kCommonMessageDuration or for the end of its sound.
 *
 * @param text   near pointer to its paragraphs, with a 0 after each and one more at the end
 * @param arrows near pointer to the rectangles of the arrows
 * @param window whether it's in the frame that msgDrawFrame() has drawn
 * @param message its number, to find its voice
 */
void XentarEngine::msgShowPage(uint16 text, const MessageFont &font, const Common::Rect &rect, uint16 arrows, bool window, uint message) {
	// Size of the buffer of the original, with 8 pixels in a byte
	const uint kBufferSize = 16000;
	const uint shownLines = rect.height() / MessageFont::kLineHeight;

	const MessageSound sound = msgPlaySound(message);

	Graphics::ManagedSurface buffer(rect.width(), kBufferSize / (rect.width() / 8), Graphics::PixelFormat::createFormatCLUT8());
	const uint maxLines = buffer.h / MessageFont::kLineHeight;
	uint lineCount = 0;
	do {
		const Common::String paragraph = _icpScript.getString(text);
		const char *cur = paragraph.c_str();
		do {
			// The original doesn't check this
			if (lineCount == maxLines)
				error("XentarEngine::msgShowPage: The message is too long");

			font.drawLine(cur, *buffer.surfacePtr(), lineCount * MessageFont::kLineHeight, kMessageColor);
			++lineCount;
		} while (*cur);
		text += paragraph.size() + 1;
	} while (_icpScript.getByte(text));

	mouseHide();
	if (window) {
		pageSelect(kPageHidden);
		_hiddenPage.blitFrom(buffer, Common::Rect(rect.width(), rect.height()), rect.origin());
		msgStartSpeaker();
		screenDissolveView();
		pageSelect(kPageVram);
	} else {
		pageSelect(kPageVram);
		msgStartSpeaker();
		msgEffectWipe(buffer);
	}

	inputWaitRelease();
	_icpScript.setCommonVariable(kCommonMenuSelection, 0xFFFF);
	mouseShow();

	const uint32 start = _system->getMillis();
	const uint duration = _icpScript.getCommonWord(kCommonMessageDuration);
	uint nextVoice = 1;
	uint32 scrollStart = start;
	uint scrollDelay = _icpScript.getCommonWord(kCommonScrollDelay);
	if (!scrollDelay)
		scrollDelay = isAnimPaused() ? 3200 : 5000;
	bool scrollDown = false;
	uint line = 0;
	bool drawArrows = true;
	while (!shouldQuit()) {
		uint enabled = 0;
		if (line)
			enabled |= kArrowUp;
		if (line + shownLines < lineCount)
			enabled |= kArrowDown;

		if (drawArrows) {
			cursorHide();
			msgDrawArrows(arrows, enabled, window);
			cursorRestore();
			drawArrows = false;
		}

		int step = 0;
		if (scrollDown) {
			step = 1;
			scrollDown = false;
		} else if (duration) {
			if (_system->getMillis() - start >= duration && !soundIsPlaying())
				break;
		} else {
			const uint kFlags = kMenuCancel | kMenuCancelSelects | kMenuOtherArrows | kMenuNoSelection | kMenuPollOnce;
			const uint key = menuRun(arrows, kFlags, enabled, 0xFFFF, menuGetSelection());
			// The hero stops walking after a message
			_icpScript.setCommonByte(kCommonWaitRelease, 1);

			if (key & kKeyUp) {
				step = -1;
			} else if (key & kKeyDown) {
				step = 1;
			} else if (key & kMenuLeftClick) {
				menuDrawHighlight();
				if (menuGetSelection() == 0)
					step = -1;
				else if (menuGetSelection() == 1)
					step = 1;
				else
					break;
			} else if ((key & ~(uint)kKeyArrows) && !(sound == kMessageSoundEffect && soundIsPlaying())) {
				break;
			}
		}

		if ((step < 0 && (enabled & kArrowUp)) || (step > 0 && (enabled & kArrowDown))) {
			msgDrawArrows(arrows, 0, window);
			cursorHide();
			menuDrawHighlight();
			_icpScript.setCommonVariable(kCommonMenuSelection, 0xFFFF);
			msgScroll(buffer, rect, line, step);
			cursorRestore();
			drawArrows = true;
		}

		gameIdle();
		_anims.update();

		if (sound == kMessageSoundNone)
			continue;

		if (!soundIsPlaying()) {
			const uint16 linked = _icpScript.getCommonWord(kCommonLinkedMessages + nextVoice * 2);
			if (!linked)
				break;
			soundPlayVoice(linked);
			++nextVoice;
		}

		if (_system->getMillis() - scrollStart >= scrollDelay) {
			scrollStart = _system->getMillis();
			scrollDown = true;
		}
	}

	_icpScript.setCommonVariable(kCommonLinkedMessages, 0);
	_icpScript.setCommonVariable(kCommonLinkedMessages + 2, 0);
	_icpScript.setCommonVariable(kCommonMessageSound, 0);
	mouseHide();
	soundStop();
	_anims.playWait(_icpScript.getCommonWord(kCommonSpeakerSlot));
	if (!window)
		msgEffectClear();
	pageSelect(kPageVram);
	gameIdle();
}

/**
 * Show a message. On the map, it stays on the screen until the next screenUpdate().
 *
 * @param message its number, or 0 for the text that the script has put in kCommonSystemText
 * @param portrait number of the portrait on the map, unless the message gives one. 0 when there is none
 */
void XentarEngine::msgShow(uint message, const MessageFont &font, int portrait) {
	const int kLastPortrait = 0x25;

	txtSetFgBg(kMessageColor, 0);
	// It stays for the texts drawn after the message, such as the title menu
	txtSetProportional();

	// For 0, the script has put together several messages, such as random directions
	const uint16 text = message ? msgGetScene(message) : IcpScript::getCommonPointer(kCommonSystemText);
	if (!_icpScript.getWord(text))
		return;

	const bool window = isAnimPaused();
	Common::Rect rect = kMessageRect;
	const uint16 *arrowRects = kMessageArrows;
	if (window) {
		const int16 messagePortrait = _icpScript.getCommonWord(kCommonMessagePortrait);
		if (messagePortrait)
			portrait = messagePortrait;
		if (portrait < 0 || portrait > kLastPortrait)
			portrait = 0;

		pageSelect(kPageHidden);
		msgDrawFrame(portrait);
		rect = portrait ? kPortraitTextRect : kPlainTextRect;
		arrowRects = portrait ? kPortraitArrows : kPlainArrows;
	}

	// The menu functions need the rectangles in the memory of the scripts
	const uint16 arrows = _icpScript.nearAlloc(sizeof(kMessageArrows));
	for (uint i = 0; i < ARRAYSIZE(kMessageArrows); ++i)
		_icpScript.setWord(arrows + i * 2, arrowRects[i]);

	msgShowPage(text, font, rect, arrows, window, message ? message : _icpScript.getCommonWord(kCommonLinkedMessages));
	_icpScript.nearFree(arrows);
}

/**
 * ICP host functions 0xC8 to 0xCC
 * Show messages, one after the other.
 *
 * @param portrait see msgShow(), or -1 for a window at another place on the map
 * @return false when they can't be shown yet
 */
bool XentarEngine::msgSayRange(uint first, uint last, int portrait) {
	// TODO: The messages at another place on the map
	if (isAnimPaused() && portrait < 0)
		return false;

	Common::ScopedPtr<Common::SeekableReadStream> stream(_volumes.load(kVolDat, _icpScript.getCommonWord(kCommonMessageFont) + 2));
	if (!stream)
		return false;

	MessageFont font;
	font.load(*stream);

	inputWaitRelease();
	for (uint i = first; i <= last && !shouldQuit(); i += _icpScript.getCommonWord(kCommonMessageStep))
		msgShow(i, font, portrait);

	return true;
}

} // End of namespace Xentar
