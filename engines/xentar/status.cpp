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

#include "common/str.h"
#include "common/system.h"

#include "xentar/font.h"
#include "xentar/xentar.h"

namespace Xentar {

/** Members of the party, in the memory of the scripts */
enum {
	kPartyTable = 0x0442,
	kMemberSize = 56,
	kMemberCount = 3,

	kMemberMaxHp = 4,
	kMemberHp = 6,
	kMemberMaxMp = 8,
	kMemberMp = 10,
	kMemberY = 12,			///< position in the panel
	kMemberFlags = 14,		///< see MemberFlag
	kMemberGaugeLevel = 17,
	kMemberGauge = 18,		///< size of the attack gauge, from 1 to 8
	kMemberTactic = 19,
	kMemberTarget = 20,		///< which enemy is attacked
	kMemberName = 40
};

enum MemberFlag {
	kMemberMagic = 0x04,	///< fights with magic only
	kMemberPresent = 0x80
};

/** Commands under the map. In the mask of the enabled ones, the areas of kCommonAreaRects come first. */
enum StatusCommand {
	kCommandItems = 0x0100,
	kCommandMagic = 0x0200,
	kCommandEquip = 0x0800
};

enum {
	kPanelX = 32,
	kPanelY = 304,
	kPanelWidth = 576,
	kPanelHeight = 72,
	kBottomLineY = 358,		///< commands and gold

	kGaugeColor = 6,
	kEmptyColor = 2			///< lost HP and MP
};

/** @return a near pointer to a member of the party */
static uint16 getMember(uint index) {
	return IcpScript::getCommonPointer(kPartyTable) + index * kMemberSize;
}

/** @return the last 3 digits of a number, as the original doesn't show the others */
static Common::String formatPoints(uint16 value) {
	const Common::String text = Common::String::format("%3u", value);
	return text.substr(text.size() - 3);
}

void XentarEngine::statusSetTextColors() {
	txtSetFgBg(7, 0);
}

// ICP host function 0x80. Draw the panel under the map
void XentarEngine::statusDrawPanel() {
	if (_icpScript.getCommonByte(kCommonNoFrame))
		return;

	cursorHide();
	txtPushColors();
	statusSetTextColors();

	pageSelect(kPageHidden);
	boxFillRect(kPanelX, kPanelY, kPanelWidth, kPanelHeight, 0);
	for (uint i = 0; i < kMemberCount; ++i)
		statusDrawMember(getMember(i));

	if (_icpScript.getCommonByte(kCommonNoFadeIn)) {
		// TODO: The commands of the fights
	} else {
		statusDrawCommands();
		statusDrawGold();
	}

	copyArea(kPageVram, Common::Point(kPanelX, kPanelY), kPageHidden,
		Common::Rect(kPanelX, kPanelY, kPanelX + kPanelWidth, kPanelY + kPanelHeight));
	pageSelect(kPageVram);

	cursorRestore();
	txtPopColors();

	_icpScript.setCommonVariable(kCommonPanelSelection, 0xFFFF);
	_icpScript.setCommonVariable(kCommonFightSelection, 0xFFFF);
}

void XentarEngine::statusDrawMember(uint16 member) {
	if (!(_icpScript.getByte(member + kMemberFlags) & kMemberPresent))
		return;

	txtSelectWindowFont();
	_textCursor = Common::Point(32, _icpScript.getWord(member + kMemberY));
	txtPuts(_icpScript.getString(member + kMemberName));

	statusDrawGaugeSize(member);
	statusDrawTactic(member);
	statusDrawTarget(member);
	statusDrawHp(member);
	statusDrawMp(member);
}

void XentarEngine::statusDrawGaugeSize(uint16 member) {
	if (_icpScript.getByte(member + kMemberFlags) & kMemberMagic)
		return;

	txtResetStyle();
	statusSetTextColors();
	_textCursor = Common::Point(112, _icpScript.getWord(member + kMemberY));
	txtPutsSymbols("\xEB\xA3\xEB\xA4\xEB\xA4\xEB\xA4\xEB\xA5");
	txtPuts(Common::String::format(" G%1u", _icpScript.getByte(member + kMemberGauge)));

	statusDrawAttackGauge(member);
}

// ICP host function 0x81
void XentarEngine::statusDrawAttackGauge(uint16 member) {
	const uint kGaugeSize = 8;

	const byte flags = _icpScript.getByte(member + kMemberFlags);
	if ((flags & kMemberMagic) || !(flags & kMemberPresent))
		return;

	cursorHide();
	_icpScript.setCommonVariable(kCommonMenuSelection, 0xFFFF);

	const int y = _icpScript.getWord(member + kMemberY) + 4;
	for (uint i = 1; i <= kGaugeSize; ++i) {
		byte color = kEmptyColor;
		if (i <= _icpScript.getByte(member + kMemberGauge))
			color = i <= _icpScript.getByte(member + kMemberGaugeLevel) ? kGaugeColor : 3;
		boxFillRect(112 + i * 8, y, 6, 8, color);
	}

	cursorRestore();
}

// ICP host function 0x82
void XentarEngine::statusDrawTarget(uint16 member) {
	txtResetStyle();
	cursorHide();
	statusSetTextColors();
	_textCursor = Common::Point(296, _icpScript.getWord(member + kMemberY));

	const byte symbol = 0xA6 + _icpScript.getByte(member + kMemberTarget);
	txtPutsSymbols(Common::String('\xEB') + (char)symbol);
	cursorRestore();
}

// ICP host function 0x83
void XentarEngine::statusDrawTactic(uint16 member) {
	const uint kFirstTactic = 0x157C;

	cursorHide();
	txtSelectWindowFont();
	statusSetTextColors();
	_textCursor = Common::Point(224, _icpScript.getWord(member + kMemberY));

	if (!(_icpScript.getByte(member + kMemberFlags) & kMemberMagic)) {
		txtClearSpan(72, true);
		txtPutsAligned(_icpScript.getString(msgGetSystem(kFirstTactic + _icpScript.getByte(member + kMemberTactic))), 64, 0);
	}
	cursorRestore();
}

// ICP host function 0x84. With many HP, the bar has two lines
void XentarEngine::statusDrawHp(uint16 member) {
	const int kBarX = 416;
	const int kBarWidth = 184;

	if (!(_icpScript.getByte(member + kMemberFlags) & kMemberPresent))
		return;

	txtResetStyle();
	cursorHide();
	statusSetTextColors();

	const int y = _icpScript.getWord(member + kMemberY);
	const uint16 hp = _icpScript.getWord(member + kMemberHp);
	const uint16 maxHp = _icpScript.getWord(member + kMemberMaxHp);
	_textCursor = Common::Point(328, y);
	txtPuts("HP:" + formatPoints(hp) + "/" + formatPoints(maxHp));

	const int maxLength = MIN(maxHp >> 1, kBarWidth * 2);
	const int length = MIN(hp >> 1, maxLength);

	_boxColor = 0;
	if (maxLength > kBarWidth) {
		boxFillRect(kBarX, y + 7, kBarWidth, 2, _boxColor);
		boxFillRect(kBarX, y + 16, kBarWidth, 2, _boxColor);
		statusDrawBar(kBarX, y, kBarWidth, 7, MIN(length, kBarWidth), kBarWidth, kGaugeColor);
		statusDrawBar(kBarX, y + 9, kBarWidth, 7, MAX(length - kBarWidth, 0), maxLength - kBarWidth, kGaugeColor);
	} else {
		boxFillRect(kBarX, y + 14, kBarWidth, 2, _boxColor);
		statusDrawBar(kBarX, y, kBarWidth, 14, length, maxLength, kGaugeColor);
	}
	cursorRestore();
}

/** Draw a bar: what is left, what was lost, then black up to the end. */
void XentarEngine::statusDrawBar(int x, int y, int width, int height, int length, int maxLength, byte color) {
	boxFillRect(x, y, length, height, color);
	boxFillRect(x + length, y, maxLength - length, height, kEmptyColor);
	boxFillRect(x + maxLength, y, width - maxLength, height, 0);
}

// ICP host function 0x85. Only the member who fights with magic has MP
void XentarEngine::statusDrawMp(uint16 member) {
	const byte kNeededFlags = kMemberMagic | kMemberPresent;
	const int kBarWidth = 88;

	if ((_icpScript.getByte(member + kMemberFlags) & kNeededFlags) != kNeededFlags)
		return;

	txtResetStyle();
	cursorHide();
	statusSetTextColors();

	const uint16 mp = _icpScript.getWord(member + kMemberMp);
	const uint16 maxMp = _icpScript.getWord(member + kMemberMaxMp);
	_textCursor = Common::Point(112, _icpScript.getWord(member + kMemberY));
	txtPuts("MP:" + formatPoints(mp) + "/" + formatPoints(maxMp));

	// A bar that is too long is drawn at half its size, with another color
	int length = mp >> 2;
	int maxLength = maxMp >> 2;
	byte color = 15;
	if (maxLength > kBarWidth) {
		length = (length + 1) >> 1;
		maxLength = MIN((maxLength + 1) >> 1, kBarWidth);
		color = 7;
	}
	length = MIN(length, maxLength);

	boxFillRect(200, 340, length, 14, color);
	boxFillRect(200 + length, 340, maxLength - length, 14, kEmptyColor);
	cursorRestore();
}

// ICP host function 0x86
void XentarEngine::statusDrawGold() {
	const uint kGoldMessage = 0x152C;

	if (!_icpScript.getCommonByte(kCommonAnimPaused))
		return;

	txtResetStyle();
	cursorHide();
	statusSetTextColors();
	_textCursor = Common::Point(424, kBottomLineY);

	const uint32 gold = _icpScript.getCommonWord(kCommonGold) | ((uint32)_icpScript.getCommonWord(kCommonGold + 2) << 16);
	Common::String number = Common::String::format("%u", gold);
	for (int i = (int)number.size() - 3; i > 0; i -= 3)
		number.insertChar(',', i);

	const Common::String label = _icpScript.getString(msgGetSystem(kGoldMessage));
	txtPutsAligned(Common::String::format("%s %10s", label.c_str(), number.c_str()), 176, 6);
	cursorRestore();
}

/**
 * Give gold to the player. The number on the screen goes up in several steps.
 *
 * ICP host function 0xD3
 */
void XentarEngine::goldAdd(uint amount) {
	const uint32 kMaxGold = 99999999;
	const uint kStepDuration = 8;

	pageSelect(kPageVram);
	uint32 start = _system->getMillis();
	while (amount && !shouldQuit()) {
		uint step = 1;
		if (amount >= 10000)
			step = 1000;
		else if (amount >= 1000)
			step = 100;
		else if (amount >= 100)
			step = 10;

		uint32 gold = _icpScript.getCommonWord(kCommonGold) | ((uint32)_icpScript.getCommonWord(kCommonGold + 2) << 16);
		gold = MIN<uint32>(gold + step, kMaxGold);
		_icpScript.setCommonVariable(kCommonGold, gold & 0xFFFF);
		_icpScript.setCommonVariable(kCommonGold + 2, gold >> 16);
		statusDrawGold();
		if (gold == kMaxGold)
			break;

		amount -= step;
		while (_system->getMillis() - start < kStepDuration && !shouldQuit())
			idle();
		start = _system->getMillis();
	}

	pageSelect(kPageHidden);
	statusDrawGold();
	pageSelect(kPageVram);
}

/**
 * Find if the party has an item with one of these flags.
 *
 * ICP host function 0xD5
 */
bool XentarEngine::itemHaveWithFlags(uint first, uint last, uint16 flags) const {
	const uint kItemSize = 8;

	for (uint i = first; i < last; ++i) {
		if ((_icpScript.getCommonWord(kCommonItems + i * kItemSize) & flags) && _icpScript.getCommonByte(kCommonItemCounts + i))
			return true;
	}

	return false;
}

/** @return a bit for each spell that can be used outside of the fights */
uint XentarEngine::magicGetMenuMask() const {
	if (!_icpScript.getCommonByte(kCommonSecondCompanion))
		return 0;

	const int16 mp = _icpScript.getWord(getMember(2) + kMemberMp);
	uint mask = 0;
	if (mp >= 5)
		mask |= 1;
	if (mp >= 8 && !_icpScript.getCommonByte(kCommonNoSecondSpell))
		mask |= 2;

	return mask;
}

/** Draw the commands under the members of the party, and find which ones can be used. */
void XentarEngine::statusDrawCommands() {
	const uint kFirstCommand = 0x1522;
	const uint kCommandCount = 6;

	uint mask = 0x340F;
	if (!_icpScript.getCommonByte(kCommonNoEquip))
		mask |= kCommandEquip;
	if (_icpScript.getByte(getMember(1) + kMemberFlags) & kMemberPresent)
		mask |= 0x70;
	if (_icpScript.getByte(getMember(2) + kMemberFlags) & kMemberPresent)
		mask |= 0x80;
	if (itemHaveWithFlags(0x70, 0x80, _icpScript.getCommonWord(kCommonUsableItemFlag)) ||
			_icpScript.getCommonWord(kCommonSpecialItems) || _icpScript.getCommonWord(kCommonSpecialItems + 2))
		mask |= kCommandItems;
	if (magicGetMenuMask())
		mask |= kCommandMagic;

	_icpScript.setCommonVariable(kCommonEnabledCommands, mask);
	statusDrawCommandLine(kFirstCommand, kCommandCount);
}

void XentarEngine::statusDrawCommandLine(uint firstMessage, uint count) {
	cursorHide();
	txtSelectWindowFont();
	statusSetTextColors();
	boxFillRect(kPanelX, kBottomLineY, kPanelWidth, 18, 0);

	const uint enabled = _icpScript.getCommonWord(kCommonEnabledCommands);
	uint16 rect = IcpScript::getCommonPointer(kCommonCommandRects);
	int x = kPanelX;
	for (uint i = 0; i < count; ++i) {
		const Common::String text = _icpScript.getString(msgGetSystem(firstMessage + i));
		if (text.empty())
			break;

		if (enabled & (kCommandItems << i))
			_textStyle &= ~kTextHalftone;
		else
			_textStyle |= kTextHalftone;

		_textCursor = Common::Point(x, kBottomLineY);
		txtPuts(text);

		const int width = SystemFont::getTextWidth(text, _textStyle);
		_icpScript.setWord(rect, x);
		_icpScript.setWord(rect + 2, kBottomLineY);
		_icpScript.setWord(rect + 4, width);
		_icpScript.setWord(rect + 6, 18);
		rect += 8;
		x += width + 16;
	}

	_textStyle &= ~kTextHalftone;
	_icpScript.setWord(rect, 0xFFFF);
	cursorRestore();
}

} // End of namespace Xentar
