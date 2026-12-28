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
#include "common/textconsole.h"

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
	kFirstEffect = 0xC0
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

	cursorHide();
	fightDrawTiles();
	// TODO: The numbers over the fighters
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
}

} // End of namespace Xentar
