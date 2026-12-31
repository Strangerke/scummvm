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
#include "xentar/party.h"
#include "xentar/xentar.h"

namespace Xentar {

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
	kBottomLineY = 358,

	kMessageKnowledge = 0x187E,

	kGaugeColor = 6,
	kEmptyColor = 2	
};

/** @return the last 3 digits of a number, as the original doesn't show the others */
static Common::String formatPoints(uint16 value) {
	const Common::String text = Common::String::format("%3u", value);
	return text.substr(text.size() - 3);
}

void XentarEngine::statusSetTextColors() {
	txtSetFgBg(7, 0);
}

// ICP host function 0x80.
// Draw the panel under the map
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
		statusDrawFightCommands();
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

// ICP host function 0x84.
// With many HP, the bar has two lines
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

// A bar that is too long is drawn at half its size, with another color
void XentarEngine::statusDrawScaledBar(int x, int y, int width, int length, int maxLength, byte color, byte halfColor, byte noneColor, int height) {
	if (maxLength > width) {
		length = (length + 1) >> 1;
		maxLength = MIN((maxLength + 1) >> 1, width);
		color = halfColor;
	}
	length = MIN(length, maxLength);

	boxFillRect(x, y, length, height, color);
	boxFillRect(x + length, y, maxLength - length, height, length ? (byte)kEmptyColor : noneColor);
}

// ICP host function 0x85.
// Only the member who fights with magic has MP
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

	statusDrawScaledBar(200, 340, kBarWidth, mp >> 2, maxMp >> 2, 15, 7, kEmptyColor, 14);
	cursorRestore();
}

static Common::String formatGold(uint32 gold) {
	Common::String number = Common::String::format("%u", gold);
	for (int i = (int)number.size() - 3; i > 0; i -= 3)
		number.insertChar(',', i);

	return number;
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
	const Common::String label = _icpScript.getString(msgGetSystem(kGoldMessage));
	txtPutsAligned(Common::String::format("%s %10s", label.c_str(), formatGold(gold).c_str()), 176, 6);
	cursorRestore();
}

/** @return the amount to add or remove at once, to show the number changing */
static uint getGoldStep(uint amount) {
	if (amount >= 10000)
		return 1000;
	if (amount >= 1000)
		return 100;

	return amount >= 100 ? 10 : 1;
}

// ICP host function 0xD3
// Give gold to the player. The number on the screen goes up in several steps.
void XentarEngine::goldAdd(uint amount) {
	const uint32 kMaxGold = 99999999;
	const uint kStepDuration = 8;

	pageSelect(kPageVram);
	uint32 start = _system->getMillis();
	while (amount && !shouldQuit()) {
		const uint step = getGoldStep(amount);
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
		// Not the current time, to catch up when the update of the screen takes longer than a step
		start += kStepDuration;
	}

	pageSelect(kPageHidden);
	statusDrawGold();
	pageSelect(kPageVram);
}

// ICP host function 0xD4
void XentarEngine::goldSub(uint amount) {
	pageSelect(kPageVram);
	while (amount) {
		const uint step = getGoldStep(amount);
		uint32 gold = _icpScript.getCommonWord(kCommonGold) | ((uint32)_icpScript.getCommonWord(kCommonGold + 2) << 16);
		gold -= step;
		_icpScript.setCommonVariable(kCommonGold, gold & 0xFFFF);
		_icpScript.setCommonVariable(kCommonGold + 2, gold >> 16);
		statusDrawGold();
		if (!gold)
			break;

		amount -= step;
	}
}

// ICP host function 0xD6
void XentarEngine::partyHealAll() {
	for (uint i = 0; i < kMemberCount; ++i) {
		const uint16 member = getMember(i);
		_icpScript.setWord(member + kMemberHp, _icpScript.getWord(member + kMemberMaxHp));
		_icpScript.setWord(member + kMemberMp, _icpScript.getWord(member + kMemberMaxMp));
	}

	setDirtyFlags(kDirtyStatus);
}

// ICP host function 0xD9
// Let the player choose a member of the party, unless the hero is alone.
int XentarEngine::partyChooseMember(uint16 enabled) {
	const uint kFirstMessage = 0x1644;

	if (!_icpScript.getCommonByte(kCommonFirstCompanion))
		return 0;

	uint last = kFirstMessage + 1;
	if (_icpScript.getCommonByte(kCommonSecondCompanion))
		last = kFirstMessage + 2;
	if (enabled & 8)
		last = kFirstMessage + 3;

	return menuChoose(kFirstMessage, last, 1, enabled, -1);
}

// ICP host function 0x8D
void XentarEngine::memberChooseGauge(uint16 member) {
	const int level = menuChooseColumn(0x1590, 8);
	if (level < 0)
		return;

	_icpScript.setByte(member + kMemberGauge, level + 1);
	if (!_icpScript.getCommonByte(kCommonNoFadeIn))
		_icpScript.setByte(member + kMemberGaugeLevel, level + 1);
	setDirtyFlags(kDirtyStatus);
}

// ICP host function 0x8E
void XentarEngine::memberChooseTactic(uint16 member) {
	const int tactic = menuChoose(0x1586, 0x158B, 1, 0xFFFF, _icpScript.getByte(member + kMemberTactic));
	if (tactic < 0)
		return;

	_icpScript.setByte(member + kMemberTactic, tactic);
	setDirtyFlags(kDirtyStatus);
}

// ICP host function 0x8F.
// The first line of the menu is its title
void XentarEngine::memberChooseTarget(uint16 member) {
	const int target = menuChoose(0x159A, 0x159D, 1, 0xFFFE, _icpScript.getByte(member + kMemberTarget) + 1);
	if (target < 1)
		return;

	_icpScript.setByte(member + kMemberTarget, target - 1);
	setDirtyFlags(kDirtyStatus);
}

// ICP host function 0xD5
// Find if the party has an item with one of these flags.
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

// ICP host function 0xDD.
// Look for an item that can be used at this place
bool XentarEngine::itemHaveUsable() const {
	return itemHaveWithFlags(0x70, 0x80, _icpScript.getCommonWord(kCommonUsableItemFlag));
}

// ICP host function 0xDE
bool XentarEngine::itemHaveSpecial() const {
	return _icpScript.getCommonWord(kCommonSpecialItems) || _icpScript.getCommonWord(kCommonSpecialItems + 2);
}

// ICP host function 0xA2.
// The panel is drawn again after the last one
void XentarEngine::itemUseOne(uint item) {
	const byte count = _icpScript.getCommonByte(kCommonItemCounts + item);
	if (!count)
		return;

	_icpScript.setCommonByte(kCommonItemCounts + item, count - 1);
	if (count > 1)
		return;

	if (_icpScript.getCommonByte(kCommonNoFadeIn))
		_icpScript.setCommonVariable(kCommonFightDirtyFlags, _icpScript.getCommonWord(kCommonFightDirtyFlags) | 0x80);
	else
		setDirtyFlags(kDirtyStatus);
}

// ICP host function 0xD2
void XentarEngine::itemAdd(uint item, uint count) {
	const byte kMaxCount = 99;

	const byte sum = _icpScript.getCommonByte(kCommonItemCounts + item) + count;
	_icpScript.setCommonByte(kCommonItemCounts + item, MIN(sum, kMaxCount));
}

// ICP host functions 0xFA to 0xFD, and 0x101
// Give an item to the player, or gold when the item is 0, and show the message
void XentarEngine::itemReward(uint item, uint count, uint message) {
	const uint kItemNames = 5000;

	screenUpdate();
	if (!count) {
		msgShowWait(message + 2);
	} else {
		// TODO: Play the music of the rewards, then the previous one again
		const Common::String text = item ? _icpScript.getString(msgGetSystem(kItemNames + item)) : formatGold(count);
		_icpScript.setString(IcpScript::getCommonPointer(kCommonFormattedText), text);
		msgShowWait(item ? message + 1 : message);
		if (item)
			itemAdd(item, count);
		else
			goldAdd(count);
	}

	_icpScript.setCommonByte(kCommonWaitRelease, 1);
}

/**
 * ICP host function 0xD7
 * Get the members of the party.
 *
 * @param hurtOnly only the ones who don't have all their HP
 * @return a bit for each member
 */
uint XentarEngine::partyGetMembers(bool hurtOnly) const {
	const uint16 fighters = _icpScript.getCommonWord(kCommonFighters);
	uint result = 0;
	for (uint i = 0; i < kMemberCount; ++i) {
		if (i == 1 && !_icpScript.getCommonByte(kCommonFirstCompanion))
			continue;
		if (i == 2 && !_icpScript.getCommonByte(kCommonSecondCompanion))
			continue;
		if (_icpScript.getCommonByte(kCommonNoFadeIn) && (_icpScript.getWord(fighters + i * kFighterSize + kFighterFlags) & kFighterAbsent))
			continue;

		const uint16 member = getMember(i);
		if (!hurtOnly || (int16)_icpScript.getWord(member + kMemberHp) < (int16)_icpScript.getWord(member + kMemberMaxHp))
			result |= 1 << i;
	}

	return result;
}

// ICP host function 0xDA
// Copy the HP and MP of the fighters to the party, or the other way around when a fight starts.
void XentarEngine::partySyncFighters(bool toParty) {
	const uint16 fighters = _icpScript.getCommonWord(kCommonFighters);
	for (uint i = 0; i < kMemberCount; ++i) {
		const uint16 member = getMember(i);
		const uint16 fighter = fighters + i * kFighterSize;
		if (toParty) {
			_icpScript.setWord(member + kMemberHp, _icpScript.getWord(fighter + kFighterHp));
			_icpScript.setWord(member + kMemberMp, _icpScript.getWord(fighter + kFighterMp));
		} else {
			_icpScript.setWord(fighter + kFighterHp, _icpScript.getWord(member + kMemberHp));
			_icpScript.setWord(fighter + kFighterMp, _icpScript.getWord(member + kMemberMp));
		}
	}
}

// ICP host function 0xDB
// Add a companion to the party, or remove it.
void XentarEngine::partySetMember(uint index, bool present) {
	const uint16 flags = getMember(index) + kMemberFlags;
	_icpScript.setCommonByte(index == 1 ? kCommonFirstCompanion : kCommonSecondCompanion, present ? 1 : 0);
	if (present) {
		_icpScript.setByte(flags, _icpScript.getByte(flags) | kMemberPresent);
		mapShowObject(index);
	} else {
		_icpScript.setByte(flags, _icpScript.getByte(flags) & ~kMemberPresent);
		mapHideObject(index);
	}
	setDirtyFlags(kDirtyStatus);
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
	if (itemHaveUsable() || itemHaveSpecial())
		mask |= kCommandItems;
	if (magicGetMenuMask())
		mask |= kCommandMagic;

	_icpScript.setCommonVariable(kCommonEnabledCommands, mask);
	statusDrawCommandLine(kFirstCommand, kCommandCount);
}

// The same during the fights: the spells are commands too.
void XentarEngine::statusDrawFightCommands() {
	const uint kFirstCommand = 0x1536;
	const uint kCommandCount = 7;

	uint mask = 0x200F;
	if (_icpScript.getByte(getMember(1) + kMemberFlags) & kMemberPresent)
		mask |= 0x70;
	if (_icpScript.getCommonByte(kCommonNoFadeIn) == 1)
		mask |= 0x4000;
	if (_icpScript.getByte(getMember(2) + kMemberFlags) & kMemberPresent) {
		mask |= 0x80;
		const int16 mp = _icpScript.getWord(getMember(2) + kMemberMp);
		for (uint i = 0; i < kSpellCount && !_icpScript.getCommonByte(kCommonFleeing); ++i) {
			if (_icpScript.getCommonByte(kCommonSpellLevels + i) && mp >= kSpellCosts[i])
				mask |= 0x200 << i;
		}
	}
	if (itemHaveWithFlags(0x70, 0x80, 0x10))
		mask |= kCommandItems;

	_icpScript.setCommonVariable(kCommonEnabledCommands, mask);
	statusDrawCommandLine(kFirstCommand, kCommandCount);
}

void XentarEngine::statusDrawCommandLine(uint firstMessage, uint count) {
	cursorHide();
	txtSelectWindowFont();
	statusSetTextColors();
	boxFillRect(kPanelX, kBottomLineY, kPanelWidth, 18, 0);

	// What the party knows about the enemies, on the right
	if (_icpScript.getCommonByte(kCommonNoFadeIn)) {
		_textCursor = Common::Point(kPanelX, kBottomLineY);
		formatNumber(_icpScript.getCommonWord(kCommonKnowledge));
		txtPutsAligned(_icpScript.getString(msgGetSystem(kMessageKnowledge)), kPanelWidth, kAlignRight);
	}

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
