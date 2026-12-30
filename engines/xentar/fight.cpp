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

#include "common/endian.h"
#include "common/system.h"
#include "common/textconsole.h"

#include "xentar/font.h"
#include "xentar/map.h"
#include "xentar/party.h"
#include "xentar/xentar.h"

namespace Xentar {

/** The tiles of a fight have 4 layers: the place, then up to 3 fighters */
enum {
	kFightWidth = 36,
	kFightHeight = 13,
	kLayerCount = 4,
	kCellSize = kLayerCount * 2,
	kRowSize = kFightWidth * kCellSize,
	kFightTilesSize = kFightHeight * kRowSize,

	kNoTile = 0xFFFF,
	kNoPicture = 0xFF,
	kFirstEffect = 0xC0,
	kCastPictures = 0x7F,	///< pictures from kFighterCastPicture, instead of an animation

	kLastEnemy = 0x2F,		///< its picture is the place
	kFleeingEnemy = 0x36	///< the party has to let it go
};

// Time that the original needs to draw a tile of the fighters, in microseconds. Measured on a video of the original
static const uint kFightTileDuration = 800;

/** Result of a round, and of the fight. From kFightCommand, the player has chosen a command of the panel. */
enum FightResult {
	kFightContinue = 0,
	kFightMemberDying = 1,
	kFightLastEnemy = 2,
	kFightEnemyFlees = 3,
	kFightSpell = 4,
	kFightWon = 5,
	kFightFled = 6,
	kFightMemberDead = 7,	///< then one for each member of the party
	kFightCommand = 9
};

enum {
	kFirstSpell = 4,
	kSpellHeal = 0
};

/** Pictures that aren't in the sequence of the fight: targets and magic. Their tiles follow each other in the back buffer. */
static const struct {
	uint16 tile;
	byte width;
	byte height;
} kEffects[] = {
	{ 0x024, 2, 2 }, { 0x074, 2, 2 }, { 0x026, 2, 2 }, { 0x382, 2, 2 }, { 0x384, 2, 2 },
	{ 0x076, 2, 2 }, { 0x38C, 2, 2 }, { 0x38E, 2, 2 }, { 0x390, 2, 2 }, { 0x395, 3, 3 },
	{ 0x0C4, 3, 3 }, { 0x392, 3, 3 }, { 0x386, 3, 2 }, { 0x389, 3, 2 }
};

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

// ICP host function 0xE2
// Hide the pictures drawn over the fighters.
void XentarEngine::fightHideEffects() {
	const uint16 effects = _icpScript.getCommonWord(kCommonFightEffects);
	for (uint i = 0; i < kEffectCount; ++i) {
		const uint16 flags = effects + i * kFighterSize + kFighterFlags;
		_icpScript.setWord(flags, _icpScript.getWord(flags) | kFighterUnused);
	}
}

byte *XentarEngine::fightGetTiles(uint16 variable) {
	Common::Array<byte> *block = getFarBlock(_icpScript.getCommonWord(variable));
	if (!block || block->size() < kFightTilesSize)
		error("XentarEngine::fightGetTiles: The tiles aren't allocated");

	return block->data();
}

// Add the tiles of a fighter, in the first free layer of each cell. The original doesn't check the bottom of the view.
void XentarEngine::fightAddFighter(byte *tiles, uint16 fighter) {
	const uint kPictureCount = 0x40;

	const uint left = _icpScript.getByte(fighter + kFighterX);
	const uint top = _icpScript.getByte(fighter + kFighterY);
	const byte picture = _icpScript.getByte(fighter + kFighterPicture);
	if ((_icpScript.getWord(fighter + kFighterFlags) & kFighterGone) || picture == kNoPicture)
		return;

	uint width, height;
	uint16 data = 0;
	const uint effect = picture - kFirstEffect;
	if (picture >= kFirstEffect) {
		if (effect >= ARRAYSIZE(kEffects))
			error("XentarEngine::fightAddFighter: Wrong picture %02X", picture);
		width = kEffects[effect].width;
		height = kEffects[effect].height;
	} else {
		const byte index = picture + _icpScript.getByte(fighter + kFighterFirstPicture);
		if (index >= kPictureCount)
			return;

		const uint16 sequence = _icpScript.getCommonWord(kCommonFightSequence);
		const uint16 base = sequence - kSequenceHeaderSize;
		data = base + _icpScript.getWord(base + _icpScript.getWord(sequence) + index * 2);
		width = _icpScript.getWord(data);
		height = _icpScript.getWord(data + 2);
	}

	for (uint y = 0; y < height && top + y < kFightHeight; ++y) {
		for (uint x = 0; x < width && left + x < kFightWidth; ++x) {
			const uint16 tile = data ? _icpScript.getWord(data + 4 + (y * width + x) * 2) : kEffects[effect].tile + y * kTilesPerRow + x;
			byte *cell = tiles + (top + y) * kRowSize + (left + x) * kCellSize;
			for (uint layer = 1; layer < kLayerCount; ++layer) {
				if (READ_LE_UINT16(cell + layer * 2) == kNoTile) {
					WRITE_LE_UINT16(cell + layer * 2, tile);
					break;
				}
			}
		}
	}
}

// Draw the cells that have changed. As on the map, the place can hide the fighters.
void XentarEngine::fightDrawTiles() {
	const byte kTransparentColor = 8;
	const byte kInFront = 8;

	const byte *tiles = fightGetTiles(kCommonFightTiles);
	byte *shownTiles = fightGetTiles(kCommonFightShownTiles);
	for (uint i = 0; i < kFightWidth * kFightHeight; ++i) {
		const byte *cell = tiles + i * kCellSize;
		if (!memcmp(cell, shownTiles + i * kCellSize, kCellSize))
			continue;

		const int left = kMapViewX + i % kFightWidth * kTileSize;
		const int top = kMapViewY + i / kFightWidth * kTileSize;
		for (uint layer = 0; layer < kLayerCount; ++layer) {
			uint tile = READ_LE_UINT16(cell + layer * 2);
			if (tile == kNoTile)
				continue;
			tile &= kTileMask;
			const uint place = READ_LE_UINT16(cell) & kTileMask;
			if (tile >= kTileMax || place >= kTileMax)
				error("XentarEngine::fightDrawTiles: Wrong tile %u", tile);

			for (int y = 0; y < kTileSize; ++y) {
				const Graphics::ManagedSurface &pictures = _backBuffers[_backBuffer];
				const byte *src = (const byte *)pictures.getBasePtr(tile % kTilesPerRow * kTileSize, tile / kTilesPerRow * kTileSize + y);
				const byte *mask = (const byte *)pictures.getBasePtr(place % kTilesPerRow * kTileSize, place / kTilesPerRow * kTileSize + y);
				byte *dst = (byte *)_screen->getBasePtr(left, top + y);
				for (int x = 0; x < kTileSize; ++x) {
					if (!layer)
						dst[x] = src[x] & ~kInFront;
					else if (src[x] != kTransparentColor && !(mask[x] & kInFront))
						dst[x] = src[x];
				}
			}
		}
	}
	_screen->addDirtyRect(Common::Rect(kMapViewX, kMapViewY, kMapViewX + kFightWidth * kTileSize, kMapViewY + kFightHeight * kTileSize));
	memcpy(shownTiles, tiles, kFightTilesSize);
}

// Draw the points lost or won by the fighters.
void XentarEngine::fightDrawNumbers() {
	const uint16 fighters = _icpScript.getCommonWord(kCommonEnemies);
	const byte *glyphs = _useBiosFont && !_biosFont.empty() ? _biosFont.data() : nullptr;
	for (uint i = 0; i < kEnemyCount + kMemberCount; ++i) {
		const uint16 fighter = fighters + i * kFighterSize;
		const byte type = _icpScript.getByte(fighter + kFighterNumberType);
		if ((_icpScript.getWord(fighter + kFighterFlags) & kFighterGone) || type == kNumberNone)
			continue;

		Common::Point pos(256, 136);
		if (i >= kEnemyCount || _icpScript.getCommonWord(kCommonEnemyType) != kLastEnemy) {
			const uint x = _icpScript.getByte(fighter + kFighterX);
			if (x > kFightWidth - 2)
				continue;
			pos = Common::Point(kMapViewX + x * kTileSize, 64 + _icpScript.getByte(fighter + kFighterY) * kTileSize);
		}

		const bool isEnemy = _icpScript.getByte(fighter + kFighterIsEnemy) != 0;
		int16 number = _icpScript.getWord(fighter + kFighterNumber);
		byte color = isEnemy ? 6 : 3;
		if (type == kNumberDamage) {
			number = -number;
			color = isEnemy ? 2 : 8;
		}

		const Common::String text = Common::String::format("%+4i", number);
		for (uint j = 0; j < text.size(); ++j, pos.x += 8)
			SystemFont::drawOutlinedChar(text[j], *_screen, pos, color, 0, glyphs);
	}
}

void XentarEngine::fightDrawParty() {
	const uint flags = _icpScript.getCommonWord(kCommonFightDirtyFlags);
	if (!flags)
		return;

	cursorHide();
	txtPushColors();
	statusSetTextColors();
	pageSelect(kPageVram);

	for (uint i = 0; i < kMemberCount; ++i) {
		if (flags & (kFightDirtyHp << i))
			statusDrawHp(getMember(i));
	}
	if (flags & kFightDirtyMp)
		statusDrawMp(getMember(2));
	for (uint i = 0; i < 2; ++i) {
		if (flags & (kFightDirtyGauge << i))
			statusDrawAttackGauge(getMember(i));
	}
	if (flags & kFightDirtyEnemies)
		fightDrawEnemyBars(flags);

	txtPopColors();
	cursorRestore();
}

// ICP host function 0x9D
// Draw the fight.
void XentarEngine::fightDrawScreen() {
	// The party is drawn between the enemies
	static const byte kDrawOrder[kFighterCount] = { 0, 1, 6, 2, 3, 7, 4, 5, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17 };

	byte *tiles = fightGetTiles(kCommonFightTiles);
	const uint16 map = _icpScript.getCommonWord(kCommonFightMap);
	const uint mapWidth = _icpScript.getWord(map);
	memset(tiles, 0xFF, kFightTilesSize);
	for (uint y = 0; y < kFightHeight; ++y) {
		for (uint x = 0; x < kFightWidth; ++x)
			WRITE_LE_UINT16(tiles + y * kRowSize + x * kCellSize, _icpScript.getWord(map + 4 + (y * mapWidth + x) * 2) & kTileMask);
	}

	const uint16 fighters = _icpScript.getCommonWord(kCommonEnemies);
	for (uint i = 0; i < kFighterCount; ++i)
		fightAddFighter(tiles, fighters + kDrawOrder[i] * kFighterSize);

	const byte *shownTiles = fightGetTiles(kCommonFightShownTiles);
	uint changedTiles = 0;
	for (uint i = 0; i < kFightTilesSize; i += kCellSize) {
		if (memcmp(tiles + i, shownTiles + i, kCellSize))
			++changedTiles;
	}

	cursorHide();
	fightDrawTiles();
	fightDrawNumbers();
	cursorRestore();

	if (_icpScript.getCommonWord(kCommonFightDirtyFlags) & kFightDirtyCommands) {
		statusDrawFightCommands();
		if ((int16)_icpScript.getCommonWord(kCommonFightSelection) >= 8)
			_icpScript.setCommonVariable(kCommonFightSelection, 0xFFFF);
	}
	fightDrawParty();
	if (_icpScript.getCommonWord(kCommonFightDirtyFlags) & kFightDirtyPalette)
		palFadeIn();
	_icpScript.setCommonVariable(kCommonFightDirtyFlags, 0);
	gameIdle();

	// The scripts wait after the drawing. The first one, with the whole scenery, isn't slowed down
	if (changedTiles < kFightWidth * kFightHeight)
		delay(changedTiles * kFightTileDuration / 1000);
}

// ICP host function 0xE3
// Show an animated circle on the enemies that prepare a spell.
uint XentarEngine::fightShowTargets() {
	fightHideEffects();

	uint count = 0;
	const uint16 enemies = _icpScript.getCommonWord(kCommonEnemies);
	uint16 effect = _icpScript.getCommonWord(kCommonFightEffects);
	for (uint i = 0; i < kEnemyCount; ++i) {
		const uint16 enemy = enemies + i * kFighterSize;
		const uint16 flags = _icpScript.getWord(enemy + kFighterFlags);
		if (!(flags & kFighterCasting) || (flags & kFighterInactive))
			continue;

		_icpScript.setWord(effect + kFighterFlags, 0);
		_icpScript.setByte(effect + kFighterPicture, kFirstEffect + (uint16)(9 - _icpScript.getByte(enemy + kFighterCastDelay)) % 3);
		_icpScript.setWord(effect + kFighterX, _icpScript.getWord(enemy + kFighterX) + 0x101);
		effect += kFighterSize;
		++count;
	}

	return count;
}

// ICP host function 0xE4
// The party starts to flee.
void XentarEngine::fightFlee() {
	_icpScript.setCommonByte(kCommonFleeing, 1);
	const uint16 party = _icpScript.getCommonWord(kCommonFighters);
	for (uint i = 0; i < kMemberCount; ++i) {
		const uint16 flags = party + i * kFighterSize + kFighterFlags;
		_icpScript.setWord(flags, _icpScript.getWord(flags) | kFighterFleeing);
	}
}

// ICP host function 0xE5
// Copy a part of the scenery to another place.
void XentarEngine::fightCopyMap(uint16 rect) {
	const uint kMapWidth = 40;

	const uint left = _icpScript.getByte(rect);
	const uint top = _icpScript.getByte(rect + 1);
	const uint width = _icpScript.getByte(rect + 2) - left + 1;
	const uint height = _icpScript.getByte(rect + 3) - top + 1;
	const uint16 tiles = _icpScript.getCommonWord(kCommonFightMap) + 4;
	const uint16 src = tiles + (top * kMapWidth + left) * 2;
	const uint16 dst = tiles + (_icpScript.getByte(rect + 5) * kMapWidth + _icpScript.getByte(rect + 4)) * 2;

	for (uint y = 0; y < height; ++y) {
		for (uint x = 0; x < width; ++x) {
			const uint16 offset = (y * kMapWidth + x) * 2;
			_icpScript.setWord(dst + offset, _icpScript.getWord(src + offset));
		}
	}
}

bool XentarEngine::fightIsPartyDying() const {
	const uint16 party = _icpScript.getCommonWord(kCommonFighters);
	uint16 flags = 0;
	for (uint i = 0; i < kMemberCount; ++i) {
		const uint16 fighterFlags = _icpScript.getWord(party + i * kFighterSize + kFighterFlags);
		if (!(fighterFlags & kFighterUnused))
			flags |= fighterFlags;
	}

	return flags & (kFighterDying | kFighterDead);
}

uint16 XentarEngine::fightGetStats(uint16 fighter) const {
	return _icpScript.getCommonWord(kCommonFightStats + _icpScript.getByte(fighter + kFighterIndex) * 2);
}

// Show the next picture of an animation. It starts again after its last picture, or after 0xFF.
void XentarEngine::fightAnimate(uint16 fighter, uint anim, uint last) {
	uint pos = _icpScript.getByte(fighter + kFighterAnimPos) + 1;
	if (pos > last)
		pos = 0;

	byte picture;
	if (anim == kCastPictures) {
		picture = _icpScript.getByte(fighter + kFighterCastPicture) + pos;
	} else {
		const uint16 stats = fightGetStats(fighter);
		picture = _icpScript.getByte(stats + anim + pos);
		if (picture == kNoPicture) {
			pos = 0;
			picture = _icpScript.getByte(stats + anim);
		}
	}

	_icpScript.setByte(fighter + kFighterAnimPos, pos);
	_icpScript.setByte(fighter + kFighterPicture, picture);
}

void XentarEngine::fightWait(uint16 fighter) {
	_icpScript.setByte(fighter + kFighterAnimPos, 7);
	fightAnimate(fighter, kStatWaitAnim, 7);
}

void XentarEngine::fightChangeFlags(uint16 fighter, uint16 clear, uint16 set) {
	_icpScript.setWord(fighter + kFighterFlags, (_icpScript.getWord(fighter + kFighterFlags) & ~clear) | set);
}

// Returns true when the counter reaches 0
bool XentarEngine::fightCountDown(uint16 counter) {
	const byte value = _icpScript.getByte(counter) - 1;
	_icpScript.setByte(counter, value);
	return !value;
}

// The fighters that are dying or too slow don't act at each round.
void XentarEngine::fightDoAction(uint16 fighter, uint16 member) {
	const uint16 stats = fightGetStats(fighter);
	const byte hitPicture = _icpScript.getByte(stats + kStatHitPicture);

	const uint16 flags = _icpScript.getWord(fighter + kFighterFlags);
	if (flags & kFighterAbsent)
		return;
	if (flags & kFighterDying) {
		if (fightCountDown(fighter + kFighterDeathDelay)) {
			_icpScript.setByte(fighter + kFighterNumberType, kNumberNone);
			fightChangeFlags(fighter, kFighterDying, kFighterDead);
			_icpScript.setByte(fighter + kFighterPicture, kNoPicture);
		}
		return;
	}
	if ((int16)_icpScript.getWord(fighter + kFighterHp) <= 0) {
		fightChangeFlags(fighter, 0, kFighterDying);
		_icpScript.setByte(fighter + kFighterDeathDelay, 6);
		_icpScript.setByte(fighter + kFighterPicture, hitPicture);
		return;
	}

	const int turn = _icpScript.getByte(fighter + kFighterTurn) + _icpScript.getByte(fighter + kFighterSpeed);
	const int maxSpeed = (int16)_icpScript.getCommonWord(kCommonFightMaxSpeed);
	_icpScript.setByte(fighter + kFighterTurn, turn < maxSpeed ? turn : turn - maxSpeed);
	if (turn < maxSpeed)
		return;

	if (flags & kFighterActed) {
		if (member) {
			// The attack gauge starts again
			_icpScript.setByte(member + kMemberGaugeLevel, 0);
			const uint index = _icpScript.getByte(fighter + kFighterIndex) - kEnemyCount;
			_icpScript.setCommonVariable(kCommonFightDirtyFlags, _icpScript.getCommonWord(kCommonFightDirtyFlags) | (kFightDirtyGauge << index));
		}
		fightChangeFlags(fighter, kFighterActed, 0);
		fightWait(fighter);
	} else if (flags & kFighterHit) {
		if (fightCountDown(fighter + kFighterHitDelay)) {
			fightChangeFlags(fighter, kFighterHit, 0);
			fightWait(fighter);
		} else {
			_icpScript.setByte(fighter + kFighterPicture, hitPicture);
		}
	} else {
		if (_icpScript.getByte(fighter + kFighterNumberDelay) && fightCountDown(fighter + kFighterNumberDelay))
			_icpScript.setByte(fighter + kFighterNumberType, kNumberNone);
		fightDoTurn(fighter, member);
	}
}

void XentarEngine::fightDoTurn(uint16 fighter, uint16 member) {
	const uint16 flags = _icpScript.getWord(fighter + kFighterFlags);
	const bool isMagician = _icpScript.getByte(fighter + kFighterIndex) == kEnemyCount + 2;

	if (flags & kFighterFleeing) {
		_icpScript.setByte(fighter + kFighterFleeSteps, _icpScript.getByte(fighter + kFighterFleeSteps) + 1);
		fightAnimate(fighter, kStatFleeAnim, 1);
		const byte x = _icpScript.getByte(fighter + kFighterX) + 1;
		_icpScript.setByte(fighter + kFighterX, x);
		if (x >= kFightWidth) {
			fightChangeFlags(fighter, 0, kFighterAbsent);
			_icpScript.setByte(fighter + kFighterPicture, kNoPicture);
		}
	} else if (_icpScript.getCommonByte(kCommonFleeing) == 1 && member) {
		// The others have started to flee before this one
		fightChangeFlags(fighter, 0, kFighterFleeing);
		if (isMagician)
			_icpScript.setCommonByte(kCommonFleeing, 2);
	} else if (flags & kFighterCasting) {
		if (_icpScript.getByte(fighter + kFighterIsEnemy))
			fightAnimate(fighter, kStatCastAnim, 3);
		else
			fightAnimate(fighter, kCastPictures, 1);
		if (fightCountDown(fighter + kFighterCastDelay)) {
			fightChangeFlags(fighter, kFighterCasting, kFighterActed);
			_icpScript.setCommonVariable(kCommonCaster, fighter);
		}
	} else if (flags & kFighterAttacking) {
		fightAnimate(fighter, kStatAttackAnim, 7);
		const uint pos = _icpScript.getByte(fighter + kFighterAnimPos);
		if (pos < 7 && _icpScript.getByte(fightGetStats(fighter) + kStatAttackAnim + pos + 1) != kNoPicture)
			return;

		const uint16 target = member ? fightFindEnemy(_icpScript.getByte(member + kMemberTarget)) : fightFindMember();
		if (target)
			fightAttack(fighter, target);
		fightChangeFlags(fighter, kFighterAttacking, kFighterActed);
	} else {
		fightAnimate(fighter, kStatWaitAnim, 7);
		if (member ? (!isMagician && fightFillGauge(fighter, member)) : (fightEnemyWait(fighter) && !fightChooseSpell(fighter))) {
			fightChangeFlags(fighter, 0, kFighterAttacking);
			_icpScript.setByte(fighter + kFighterAnimPos, 0);
		}
	}
}

// Find the enemy to attack: the weakest one, the one who has the most HP, or the most dangerous one. Returns 0 when there is none.
uint16 XentarEngine::fightFindEnemy(uint strategy) {
	uint16 result = 0;
	int best = strategy ? 0 : 0x7FFF;
	uint count = 0;
	const uint16 enemies = _icpScript.getCommonWord(kCommonEnemies);
	for (uint i = 0; i < kEnemyCount; ++i) {
		const uint16 enemy = enemies + i * kFighterSize;
		if (_icpScript.getWord(enemy + kFighterFlags) & kFighterInactive)
			continue;

		++count;
		int value = (int16)_icpScript.getWord(enemy + kFighterHp);
		if (strategy == 2)
			value = _icpScript.getByte(enemy + kFighterAttack);
		if (strategy <= 2 && (strategy ? value > best : value < best)) {
			best = value;
			result = enemy;
		}
	}

	_icpScript.setCommonVariable(kCommonEnemiesLeft, count);
	return result;
}

// Choose a member of the party at random, or one before when this one can't be attacked.
uint16 XentarEngine::fightFindMember() {
	const uint16 party = _icpScript.getCommonWord(kCommonFighters);
	for (int i = _icpScript.getRandom(kMemberCount - 1); i >= 0; --i) {
		if (!(_icpScript.getWord(party + i * kFighterSize + kFighterFlags) & kFighterInactive))
			return party + i * kFighterSize;
	}

	return 0;
}

// About the value, and up to 1/8 more or 1/16 less
uint16 XentarEngine::randomSpread(uint16 value) {
	return value - value / 16 + _icpScript.getRandom(value / 8);
}

// Fill the attack gauge a bit more. Returns true when the fighter can attack.
bool XentarEngine::fightFillGauge(uint16 fighter, uint16 member) {
	const byte kGaugeSize = 8;
	const byte kTacticDefense = 5;

	const byte level = MIN<int>((byte)(_icpScript.getByte(member + kMemberGaugeLevel) + 1), kGaugeSize);
	_icpScript.setByte(member + kMemberGaugeLevel, level);
	_icpScript.setByte(fighter + kFighterGauge, level);
	statusDrawAttackGauge(member);

	return _icpScript.getByte(member + kMemberTactic) != kTacticDefense && level >= _icpScript.getByte(member + kMemberGauge) && !fightIsPartyDying();
}

bool XentarEngine::fightEnemyWait(uint16 enemy) {
	const byte count = _icpScript.getByte(enemy + kFighterGauge) + 1;
	_icpScript.setByte(enemy + kFighterGauge, count);
	if (count < _icpScript.getByte(enemy + kFighterWait))
		return false;

	_icpScript.setByte(enemy + kFighterWait, _icpScript.getRandom(7));
	return true;
}

void XentarEngine::fightAttack(uint16 fighter, uint16 target) {
	// In 64ths, for each level of the attack gauge
	static const byte kGaugeFactors[] = { 40, 46, 52, 58, 64, 72, 80, 88, 96 };

	const uint16 targetStats = fightGetStats(target);
	const int bonus = _icpScript.getByte(target + kFighterFleeSteps) * 4;
	uint defenseShift = 0;
	if (_icpScript.getByte(target + kFighterIndex) == kEnemyCount + 2 &&
			!(_icpScript.getByte(_icpScript.getCommonWord(kCommonEnemyStats) + kStatBehavior) & kEnemyHitsMagician))
		defenseShift = 1;

	if (_icpScript.getByte(fighter + kFighterAccuracy) < _icpScript.getRandom(50) ||
			(_icpScript.getByte(target + kFighterEvasion) << defenseShift) + bonus >= _icpScript.getRandom(150)) {
		_icpScript.setByte(target + kFighterPicture, _icpScript.getByte(targetStats + kStatDodgePicture));
		return;
	}

	// TODO: Play this sound of kStatAttackSounds
	_icpScript.nextRandom();

	int power = _icpScript.getByte(fighter + kFighterAttack);
	const int minDamage = MAX(power >> 3, 5);
	if (!_icpScript.getByte(fighter + kFighterIsEnemy)) {
		if (_icpScript.getCommonWord(kCommonEnemyType) == kFleeingEnemy)
			_icpScript.setByte(target + kFighterFleeSteps, _icpScript.getByte(target + kFighterFleeSteps) + 1);
		power = (kGaugeFactors[MIN<uint>(_icpScript.getByte(fighter + kFighterGauge), ARRAYSIZE(kGaugeFactors) - 1)] * power) >> 6;
	}

	int damage = randomSpread(power);
	damage -= randomSpread((_icpScript.getByte(target + kFighterDefense) << defenseShift) + bonus);
	if (_icpScript.getByte(fighter + kFighterCritical) >= _icpScript.getRandom(100))
		damage *= 2;
	if (damage < minDamage)
		damage = _icpScript.getRandom(minDamage);

	fightDamage(target, damage);
}

// ICP host function 0xA0
// Take HP from a fighter, and show how many.
void XentarEngine::fightDamage(uint16 fighter, int16 damage) {
	if (_icpScript.getWord(fighter + kFighterFlags) & kFighterGone)
		return;

	damage = MAX<int16>(damage, 1);
	_icpScript.setByte(fighter + kFighterHitDelay, 1);
	_icpScript.setByte(fighter + kFighterNumberDelay, 4);
	_icpScript.setByte(fighter + kFighterNumberType, kNumberDamage);
	_icpScript.setWord(fighter + kFighterNumber, damage);
	_icpScript.setByte(fighter + kFighterPicture, _icpScript.getByte(fightGetStats(fighter) + kStatHitPicture));

	const int hp = (int16)_icpScript.getWord(fighter + kFighterHp) - damage;
	_icpScript.setWord(fighter + kFighterHp, MAX(hp, 0));
	if (hp > 0) {
		fightChangeFlags(fighter, 0, kFighterHit);
	} else {
		fightChangeFlags(fighter, 0, kFighterDying);
		_icpScript.setByte(fighter + kFighterDeathDelay, 6);
		// TODO: Play a sound
	}

	const uint index = _icpScript.getByte(fighter + kFighterIndex);
	const uint16 dirtyFlags = index < kEnemyCount ? kFightDirtyEnemy << index : kFightDirtyHp << (index - kEnemyCount);
	_icpScript.setCommonVariable(kCommonFightDirtyFlags, _icpScript.getCommonWord(kCommonFightDirtyFlags) | dirtyFlags);
	if (index >= kEnemyCount)
		partySyncFighters(true);
}

bool XentarEngine::fightIsEnemyCasting() const {
	const uint16 enemies = _icpScript.getCommonWord(kCommonEnemies);
	for (uint i = 0; i < kEnemyCount; ++i) {
		const uint16 flags = _icpScript.getWord(enemies + i * kFighterSize + kFighterFlags);
		if (!(flags & kFighterInactive) && (flags & kFighterCasting))
			return true;
	}

	return false;
}

// The fewer HP an enemy has, the more likely it is to be healed.
bool XentarEngine::fightNeedsHeal() {
	const uint16 enemy = fightFindEnemy(0);
	if (!enemy)
		return false;

	const int chance = _icpScript.nextRandom() & 3;
	const int hp = (int16)_icpScript.getWord(enemy + kFighterHp);
	const int maxHp = (int16)_icpScript.getWord(enemy + kFighterMaxHp);
	for (int shift = 3; shift >= 1; --shift) {
		if ((maxHp >> shift) > hp && chance <= shift)
			return true;
	}

	return false;
}

// Let an enemy start a spell. Returns false when it attacks instead.
bool XentarEngine::fightChooseSpell(uint16 enemy) {
	// All the orders of the 4 spells, two bits for each one. The first six start with the heal
	static const byte kSpellOrders[] = {
		0xE4, 0xD8, 0xB4, 0x9C, 0x78, 0x6C, 0xC9, 0xE1, 0xB1, 0x8D, 0x2D, 0x39,
		0xC6, 0xD2, 0x1E, 0x36, 0x72, 0x4E, 0x93, 0x87, 0x63, 0x4B, 0x1B, 0x27
	};
	static const byte kSpellFlags[kSpellCount] = { 0x08, 0x01, 0x02, 0x04 };

	const byte spells = _icpScript.getByte(enemy + kFighterSpells);
	const uint16 stats = fightGetStats(enemy);
	if (!(spells & 0x0F))
		return false;
	if (!(_icpScript.getByte(stats + kStatBehavior) & kEnemyCastsTogether) && fightIsEnemyCasting())
		return false;
	if (_icpScript.getRandom(100) >= _icpScript.getByte(stats + kStatSpellChance))
		return false;

	uint order = kSpellOrders[_icpScript.getRandom(_icpScript.getCommonByte(kCommonNoFadeIn) == 2 ? 5 : 23)];
	for (uint i = 0; i < kSpellCount; ++i, order >>= 2) {
		const uint spell = order & 3;
		if (!(spells & kSpellFlags[spell]) || kSpellCosts[spell] > (int16)_icpScript.getWord(enemy + kFighterMp))
			continue;
		if (spell == kSpellHeal && !fightNeedsHeal())
			continue;

		_icpScript.setByte(enemy + kFighterSpell, kFirstSpell + spell);
		_icpScript.setByte(enemy + kFighterCastDelay, 9);
		fightChangeFlags(enemy, 0, kFighterCasting);
		return true;
	}

	return false;
}

// Set kCommonSpellTarget for the spell that is ready. Returns false when there is nobody left.
bool XentarEngine::fightChooseSpellTarget() {
	_icpScript.setCommonVariable(kCommonSpellTarget, 0);

	const uint16 caster = _icpScript.getCommonWord(kCommonCaster);
	const int spell = _icpScript.getByte(caster + kFighterSpell) - kFirstSpell;
	const byte behavior = _icpScript.getByte(_icpScript.getCommonWord(kCommonEnemyStats) + kStatBehavior);

	uint16 target = 0;
	if (!_icpScript.getByte(caster + kFighterIsEnemy)) {
		if (spell == kSpellHeal) {
			target = _icpScript.getCommonWord(kCommonHealedMember);
		} else {
			const uint16 magician = getMember(2);
			target = fightFindEnemy(_icpScript.getByte(magician + kMemberTarget));
			if (!target)
				return false;

			// With enough MP, a better spell is for all the enemies
			if (_icpScript.getCommonByte(kCommonSpellLevels + spell) > 1 && _icpScript.getCommonWord(kCommonEnemiesLeft) > 1 &&
					kSpellCosts[spell] + 2 <= (int16)_icpScript.getWord(magician + kMemberMp))
				target = 0;
		}
	} else if (spell == kSpellHeal) {
		if (!(behavior & kEnemyHealsAll) || _icpScript.getRandom(100) >= 50)
			target = fightFindEnemy(0);
	} else {
		target = fightFindMember();
		if (!target)
			return false;
		if ((behavior & kEnemyAttacksAll) && _icpScript.getRandom(100) >= 50)
			target = 0;
	}

	_icpScript.setCommonVariable(kCommonSpellTarget, target);
	return true;
}

// Let all the fighters act once.
uint XentarEngine::fightDoRound() {
	const uint kMaxFleeSteps = 5;

	const uint16 party = _icpScript.getCommonWord(kCommonFighters);
	uint16 partyFlags = 0xFFFF;
	for (uint i = 0; i < kMemberCount; ++i) {
		if (i == 1 && !_icpScript.getCommonByte(kCommonFirstCompanion))
			continue;
		if (i == 2 && !_icpScript.getCommonByte(kCommonSecondCompanion))
			continue;

		const uint16 fighter = party + i * kFighterSize;
		fightDoAction(fighter, getMember(i));

		const uint16 flags = _icpScript.getWord(fighter + kFighterFlags);
		if (flags & kFighterDead)
			return kFightMemberDead + i;
		if (flags & kFighterDying)
			return kFightMemberDying;
		if (i == 2 && (flags & kFighterAbsent) && _icpScript.getByte(fighter + kFighterFleeSteps)) {
			_icpScript.setCommonVariable(kCommonFightDirtyFlags, _icpScript.getCommonWord(kCommonFightDirtyFlags) | kFightDirtyCommands);
			_icpScript.setByte(fighter + kFighterFleeSteps, 0);
		}
		partyFlags &= flags;
	}
	if (partyFlags & kFighterAbsent)
		return kFightFled;
	if (_icpScript.getCommonWord(kCommonCaster))
		return kFightSpell;

	uint count = 0;
	const uint enemyType = _icpScript.getCommonWord(kCommonEnemyType);
	const uint16 enemies = _icpScript.getCommonWord(kCommonEnemies);
	for (uint i = 0; i < kEnemyCount; ++i) {
		const uint16 enemy = enemies + i * kFighterSize;
		if (_icpScript.getWord(enemy + kFighterFlags) & kFighterGone) {
			_icpScript.setByte(enemy + kFighterPicture, kNoPicture);
			continue;
		}

		fightDoAction(enemy, 0);
		++count;
		if (_icpScript.getCommonWord(kCommonCaster))
			return kFightSpell;
		if (enemyType == kFleeingEnemy && _icpScript.getByte(enemy + kFighterFleeSteps) >= kMaxFleeSteps && !_icpScript.getCommonByte(kCommonFleeing))
			return kFightEnemyFlees;
	}
	if (!count)
		return kFightWon;

	if (fightShowTargets())
		fightDrawScreen();

	return enemyType == kLastEnemy ? kFightLastEnemy : kFightContinue;
}

// ICP host function 0x9E
// Run the fight, until something has to be done by the script.
uint XentarEngine::fightRun() {
	const byte kKeyCancel = 0x60;	// Space or Escape

	uint32 lastRound = _system->getMillis();
	mouseShow();

	uint result = kFightContinue;
	while (!shouldQuit()) {
		gameIdle();
		fightDrawParty();

		if (result != kFightMemberDying) {
			uint key = 0;
			if (!fightIsPartyDying()) {
				key = menuRun(IcpScript::getCommonPointer(kCommonAreaRects), kMenuPollOnce | kMenuHorizontal | kMenuVertical,
					_icpScript.getCommonWord(kCommonEnabledCommands), 0xFFFE, (int16)_icpScript.getCommonWord(kCommonFightSelection));
			}

			const int selection = menuGetSelection();
			_icpScript.setCommonVariable(kCommonFightSelection, selection);
			if ((key & (kMenuLeftClick | kKeyReturn)) && selection > 0) {
				result = kFightCommand + selection;
				break;
			}
			if (_icpScript.getCommonByte(kCommonNoFadeIn) < 2 && (key & (kMenuRightClick | kKeyCancel)) && !_icpScript.getCommonByte(kCommonFleeing))
				fightFlee();
		}

		if (_system->getMillis() - lastRound < _icpScript.getCommonWord(kCommonFightDelay))
			continue;
		lastRound = _system->getMillis();

		result = fightDoRound();
		partySyncFighters(true);
		fightDrawScreen();
		if (result == kFightContinue || result == kFightMemberDying)
			continue;

		if (result == kFightSpell && !fightChooseSpellTarget()) {
			_icpScript.setCommonVariable(kCommonCaster, 0);
			result = kFightContinue;
			continue;
		}

		if (result != kFightSpell && result != kFightEnemyFlees) {
			fightHideEffects();
			fightDrawScreen();
		}
		break;
	}

	mouseHide();
	return result;
}

} // End of namespace Xentar
