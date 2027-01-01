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

#ifndef XENTAR_PARTY_H
#define XENTAR_PARTY_H

#include "xentar/icpscript.h"

namespace Xentar {

/** Members of the party, in the memory of the scripts */
enum {
	kPartyTable = 0x0442,
	kMemberSize = 56,
	kMemberCount = 3,

	kMemberExperience = 0,	///< 32 bits
	kMemberMaxHp = 4,
	kMemberHp = 6,
	kMemberMaxMp = 8,
	kMemberMp = 10,
	kMemberY = 12,
	kMemberFlags = 14,
	kMemberLevel = 16,
	kMemberGaugeLevel = 17,
	kMemberGauge = 18,		///< size of the attack gauge, from 1 to 8
	kMemberTactic = 19,
	kMemberTarget = 20,		///< which enemy is attacked
	kMemberName = 40
};

/** Units of a fight: 6 enemies, the 3 members of the party, then 9 pictures drawn over them */
enum {
	kEnemyCount = 6,
	kEffectCount = 9,
	kFighterCount = kEnemyCount + kMemberCount + kEffectCount,
	kFighterSize = 48,

	kFighterFlags = 0,
	kFighterX = 2,			///< in tiles
	kFighterY = 3,
	kFighterPicture = 4,
	kFighterFirstPicture = 5,
	kFighterTurn = 6,		///< the fighter acts when it reaches the speed of the fastest one
	kFighterIndex = 7,
	kFighterCastPicture = 8,
	kFighterAnimPos = 10,
	kFighterGauge = 11,
	kFighterSpell = 12,		///< from kFirstSpell
	kFighterNumberType = 13,	///< see FighterNumber
	kFighterAccuracy = 14,
	kFighterAttack = 16,
	kFighterSpeed = 17,
	kFighterDefense = 18,
	kFighterEvasion = 20,
	kFighterSpells = 21,	///< of an enemy, a bit for each one
	kFighterCritical = 23,	///< chance of a double attack, in percent
	kFighterHp = 24,
	kFighterMp = 26,
	kFighterMaxHp = 28,
	kFighterNumber = 32,	///< shown over the fighter
	kFighterHitDelay = 36,
	kFighterDeathDelay = 37,
	kFighterCastDelay = 38,
	kFighterNumberDelay = 39,
	kFighterWait = 40,		///< of an enemy, before its first attack
	kFighterFleeSteps = 41,	///< the enemies use it to count the attacks
	kFighterIsEnemy = 42
};

enum FighterNumber {
	kNumberNone = 0,
	kNumberDamage = 1
};

/** Parts of the screen to draw again during a fight */
enum FightDirtyFlag {
	kFightDirtyHp = 0x01,	///< a bit for each member of the party
	kFightDirtyMp = 0x08,
	kFightDirtyGauge = 0x10,	///< a bit for each of the first two members
	kFightDirtyCommands = 0x80,
	kFightDirtyEnemy = 0x0100,	///< a bit for each one
	kFightDirtyEnemies = 0x3F00,
	kFightDirtyPalette = 0x8000
};

/** Statistics of a fighter, from the data files */
enum FighterStat {
	kStatHitPicture = 53,
	kStatDodgePicture = 55,
	kStatFleeAnim = 56,
	kStatBehavior = 57,		///< of the enemies, see EnemyBehavior
	kStatCastAnim = 60,
	kStatWaitAnim = 64,
	kStatAttackAnim = 72,
	kStatAttackSounds = 80,
	kStatSpellChance = 92	///< in percent
};

enum EnemyBehavior {
	kEnemyHitsMagician = 0x01,	///< the third member of the party doesn't defend better
	kEnemyHealsAll = 0x02,		///< half of the time
	kEnemyAttacksAll = 0x04,	///< the same for the other spells
	kEnemyCastsTogether = 0x08	///< even when another enemy is preparing a spell
};

enum FighterFlag {
	kFighterAttacking = 0x0001,
	kFighterCasting = 0x0002,
	kFighterActed = 0x0004,
	kFighterHit = 0x0040,
	kFighterFleeing = 0x0800,
	kFighterDying = 0x1000,
	kFighterAbsent = 0x2000,
	kFighterDead = 0x4000,
	kFighterUnused = 0x8000,
	kFighterGone = kFighterAbsent | kFighterDead | kFighterUnused,
	kFighterInactive = kFighterDying | kFighterGone
};

/** MP of the spells. The enemies have the same ones */
enum {
	kSpellCount = 4
};
static const byte kSpellCosts[kSpellCount] = { 5, 3, 4, 5 };

enum MemberFlag {
	kMemberMagic = 0x04,	///< fights with magic only
	kMemberPresent = 0x80
};

/** @return a near pointer to a member of the party */
static inline uint16 getMember(uint index) {
	return IcpScript::getCommonPointer(kPartyTable) + index * kMemberSize;
}

} // End of namespace Xentar

#endif
