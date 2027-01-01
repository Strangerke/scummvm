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

#include "xentar/debugger.h"
#include "xentar/party.h"
#include "xentar/xentar.h"

namespace Xentar {

enum {
	kScriptLevelUp = 0x79,
	kMaxLevel = 99
};

Debugger::Debugger(XentarEngine *engine) : GUI::Debugger(), _engine(engine) {
	registerCmd("recover", WRAP_METHOD(Debugger, cmdRecover));
	registerCmd("levelup", WRAP_METHOD(Debugger, cmdLevelUp));
}

// Give all their HP and MP to the members of the party, also during a fight
bool Debugger::cmdRecover(int argc, const char **argv) {
	IcpScript &script = _engine->_icpScript;
	if (!script.getByte(getMember(0) + kMemberLevel)) {
		debugPrintf("Start or restore a game first\n");
		return true;
	}

	_engine->partyHealAll();
	if (script.getCommonByte(kCommonNoFadeIn)) {
		_engine->partySyncFighters(false);
		const uint16 flags = (kFightDirtyHp * ((1 << kMemberCount) - 1)) | kFightDirtyMp;
		script.setCommonVariable(kCommonFightDirtyFlags, script.getCommonWord(kCommonFightDirtyFlags) | flags);
	}

	debugPrintf("HP and MP recovered\n");
	return true;
}

// Give the experience of the new level to each member of the party. The script of the
// game then raises the statistics, as after a fight but without its messages.
bool Debugger::cmdLevelUp(int argc, const char **argv) {
	const int levels = argc == 2 ? atoi(argv[1]) : 0;
	if (levels < 1 || levels > kMaxLevel) {
		debugPrintf("Usage: %s <number of levels>\n", argv[0]);
		return true;
	}

	IcpScript &script = _engine->_icpScript;
	if (!script.getByte(getMember(0) + kMemberLevel)) {
		debugPrintf("Start or restore a game first\n");
		return true;
	}
	if (script.getCommonByte(kCommonNoFadeIn)) {
		debugPrintf("Wait for the end of the fight\n");
		return true;
	}

	const uint members = _engine->partyGetMembers(false);
	byte oldLevels[kMemberCount];
	for (uint i = 0; i < kMemberCount; ++i) {
		const uint16 member = getMember(i);
		oldLevels[i] = script.getByte(member + kMemberLevel);
		if (!(members & (1 << i)) || oldLevels[i] >= kMaxLevel)
			continue;

		const uint32 level = MIN<uint>(oldLevels[i] + levels, kMaxLevel);
		const uint32 experience = level * level * 16;
		script.setWord(member + kMemberExperience, experience & 0xFFFF);
		script.setWord(member + kMemberExperience + 2, experience >> 16);
	}

	const IcpError result = script.runNested(kScriptLevelUp, 0);
	if (result != kIcpErrorNone)
		debugPrintf("Error %X in the script\n", result);

	for (uint i = 0; i < kMemberCount; ++i) {
		const uint16 member = getMember(i);
		if (members & (1 << i))
			debugPrintf("%s: level %u to %u, %u HP, %u MP\n", script.getString(member + kMemberName).c_str(), oldLevels[i],
				script.getByte(member + kMemberLevel), script.getWord(member + kMemberMaxHp), script.getWord(member + kMemberMaxMp));
	}

	_engine->setDirtyFlags(kDirtyStatus);
	return true;
}

} // End of namespace Xentar
