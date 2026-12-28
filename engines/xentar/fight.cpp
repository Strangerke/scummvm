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

#include "xentar/party.h"
#include "xentar/xentar.h"

namespace Xentar {

// ICP host function 0x9F
// Draw the HP bars of the enemies. The mask starts at bit 8.
void XentarEngine::fightDrawEnemyBars(uint16 mask) {
	cursorHide();

	uint16 enemy = _icpScript.getCommonWord(kCommonEnemies);
	for (uint i = 0; i < kEnemyCount; ++i, enemy += kFighterSize) {
		if (!(mask & (0x100 << i)) || (_icpScript.getWord(enemy + kFighterFlags) & kFighterGone))
			continue;

		const uint16 hp = _icpScript.getWord(enemy + kFighterHp);
		const uint16 maxHp = _icpScript.getWord(enemy + kFighterMaxHp);
		statusDrawScaledBar(248, 251 + _icpScript.getByte(enemy + kFighterIndex) * 5, 344, (hp + 1) >> 1, (maxHp + 1) >> 1, 6, 7, 0, 4);
	}

	cursorRestore();
}

} // End of namespace Xentar
