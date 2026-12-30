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
#include "common/ptr.h"
#include "common/stream.h"
#include "common/textconsole.h"

#include "xentar/map.h"
#include "xentar/xentar.h"

namespace Xentar {

/** Objects in the data of a sequence. The list ends with 0xFF. */
enum {
	kSequenceObjectSize = 16,
	kSequenceObjectX = 1,
	kSequenceObjectY = 3
};

/** Where the party can arrive on a map */
enum {
	kEntranceSize = 18,
	kEntranceX = 4,
	kEntranceY = 6,
	kEntranceDirection = 8,
	kEntranceLimits = 10
};

/** How the bytes of the objects are copied from the data of the sequence to the table */
static const struct {
	byte src;
	byte dst;
} kObjectBytes[] = {
	{ 11, 4 }, { 12, 6 }, { 10, 8 }, { 0, 9 }, { 6, 10 }, { 7, 11 },
	{ 8, 12 }, { 9, 13 }, { 13, 14 }, { 14, 15 }, { 15, 16 }, { 5, 17 }
};

/** Half a tile in each direction: down, up, right, left, then the diagonals */
static const struct {
	int8 x;
	int8 y;
} kDirectionOffsets[] = {
	{ 0, 1 }, { 0, -1 }, { 1, 0 }, { -1, 0 }, { -1, 1 }, { -1, -1 }, { 1, -1 }, { 1, 1 }
};

/** Entry of kDirectionOffsets for each combination of the arrows */
static const byte kKeyDirections[] = { 1, 0, 1, 1, 2, 7, 6, 2, 3, 4, 5, 3, 1, 0, 1, 1 };

/** @return a near pointer to an object of the map */
uint16 XentarEngine::mapGetObject(uint index) const {
	return IcpScript::getCommonPointer(kObjectTable) + index * kObjectSize;
}

// ICP host function 0x55
void XentarEngine::mapLoad(uint map) {
	const bool useRatedArt = _icpScript.getCommonByte(kCommonUseRatedArt) != 0;
	Common::ScopedPtr<Common::SeekableReadStream> stream(_volumes.load(kVolMap, map, useRatedArt));
	if (stream)
		mapUnpack(*stream);

	_icpScript.setCommonVariable(kCommonMap, map);
	mapResetView();
	setDirtyFlags(kDirtyTiles | kDirty3dView);
}

/**
 * Unpack the tiles of a map: the width, the height, then a word for each tile.
 * With the flag 0x4000, the word is followed by the number of times it is repeated.
 */
void XentarEngine::mapUnpack(Common::SeekableReadStream &stream) {
	const uint16 kRepeated = 0x4000;

	const uint width = stream.readUint16LE();
	const uint height = stream.readUint16LE();
	uint count = width * height;
	if (count * 2 > IcpScript::kMapSize)
		error("XentarEngine::mapUnpack: The map is too large, %ux%u", width, height);

	_icpScript.setCommonVariable(kCommonMapLeft, 0);
	_icpScript.setCommonVariable(kCommonMapTop, 0);
	_icpScript.setCommonVariable(kCommonMapWidth, width);
	_icpScript.setCommonVariable(kCommonMapHeight, height);
	// After the loading of a game, the limits are the saved ones
	if (!_icpScript.getCommonByte(kCommonGameLoaded)) {
		_icpScript.setCommonVariable(kCommonMapRight, width - 1);
		_icpScript.setCommonVariable(kCommonMapBottom, height - 1);
	}

	uint16 dst = IcpScript::kMapStart;
	while (count) {
		uint16 tile = stream.readUint16LE();
		uint repeat = 1;
		if (tile & kRepeated) {
			tile &= ~kRepeated;
			repeat = CLIP<uint>(stream.readByte(), 1, count);
		}
		if (stream.eos() || stream.err())
			error("XentarEngine::mapUnpack: The map is incomplete");

		count -= repeat;
		for (; repeat; --repeat, dst += 2)
			_icpScript.setWord(dst, tile);
	}
}

// ICP host function 0x4F.
// Load the characters and the objects of a map, with their animations
void XentarEngine::sequenceLoad(uint sequence) {
	_icpScript.setCommonVariable(kCommonSequence, sequence);

	uint32 size = 0;
	const bool useRatedArt = _icpScript.getCommonByte(kCommonUseRatedArt) != 0;
	Common::ScopedPtr<Common::SeekableReadStream> stream(_volumes.openEntry(kVolSeq, sequence, useRatedArt, size));
	if (stream) {
		if (size > IcpScript::kSequenceSize)
			error("XentarEngine::sequenceLoad: The sequence %u is too large", sequence);
		for (uint i = 0; i < size; ++i)
			_icpScript.setByte(IcpScript::kSequenceStart + i, stream->readByte());
	}

	mapInitObjects();

	if (!_icpScript.getCommonByte(kCommonFirstCompanion))
		mapHideObject(1);
	if (!_icpScript.getCommonByte(kCommonSecondCompanion))
		mapHideObject(2);
}

// ICP host function 0x0B.
// Prepare the table of the objects, from the data of the sequence
void XentarEngine::mapInitObjects() {
	const uint kTableCount = 7;

	for (uint i = 0; i < kTableCount; ++i)
		_icpScript.setCommonVariable(kCommonSequenceTables + i * 2, kSequenceBase + _icpScript.getWord(IcpScript::kSequenceStart + i * 2));

	const uint16 first = kSequenceBase + _icpScript.getWord(getSequenceTable(2));
	_icpScript.setByte(first + 2, 0xC1);
	_icpScript.setByte(first + 4, 0xC3);

	// After the loading of a game, the objects are the saved ones
	const bool isLoaded = _icpScript.getCommonByte(kCommonGameLoaded) != 0;

	uint16 src = getSequenceTable(3);
	uint count = 0;
	do {
		if (count == kObjectMax)
			error("XentarEngine::mapInitObjects: Too many objects");

		if (!isLoaded) {
			const uint16 object = mapGetObject(count);
			_icpScript.setWord(object + kObjectX, _icpScript.getWord(src + kSequenceObjectX));
			_icpScript.setWord(object + kObjectY, _icpScript.getWord(src + kSequenceObjectY));
			_icpScript.setWord(object + kObjectWidth, 0);
			_icpScript.setWord(object + kObjectHeight, 0);
			for (uint i = 0; i < ARRAYSIZE(kObjectBytes); ++i)
				_icpScript.setByte(object + kObjectBytes[i].dst, _icpScript.getByte(src + kObjectBytes[i].src));
		}

		++count;
		src += kSequenceObjectSize;
	} while (_icpScript.getByte(src) != 0xFF);

	_icpScript.setCommonVariable(kCommonObjectsEnd, mapGetObject(count));
	_icpScript.setCommonVariable(kCommonObjectCount, count);

	// The size of an object depends on its sequence
	for (uint i = 0; i < count; ++i) {
		const uint16 object = mapGetObject(i);
		const uint16 data = mapGetObjectSequence(object);
		_icpScript.setWord(object + kObjectWidth, _icpScript.getWord(data));
		_icpScript.setWord(object + kObjectHeight, _icpScript.getWord(data + 2));
	}

	if (isLoaded)
		mapRedraw();
}

/** @return a near pointer to one of the tables of the sequence */
uint16 XentarEngine::getSequenceTable(uint index) const {
	return _icpScript.getCommonWord(kCommonSequenceTables + index * 2);
}

/** @return a near pointer to the images of an object: the width, the height, then the tiles */
uint16 XentarEngine::mapGetObjectSequence(uint16 object) const {
	const uint16 index = _icpScript.getByte(object + kObjectSequence) * 8 + _icpScript.getByte(object + kObjectDirection);
	const byte number = _icpScript.getByte(getSequenceTable(1) + index);
	return kSequenceBase + _icpScript.getWord(getSequenceTable(0) + number * 2);
}

// ICP host function 0x0E
void XentarEngine::mapHideObject(uint index) {
	const uint16 flags = mapGetObject(index) + kObjectFlags;
	_icpScript.setByte(flags, _icpScript.getByte(flags) | kObjectHidden);
}

// ICP host function 0x0D
void XentarEngine::mapShowObject(uint index) {
	const uint16 flags = mapGetObject(index) + kObjectFlags;
	_icpScript.setByte(flags, _icpScript.getByte(flags) & ~kObjectHidden);
}

// ICP host function 0x11
// Change the way an object moves.
void XentarEngine::mapSetObjectMode(uint index, byte mode) {
	const uint16 object = mapGetObject(index);
	_icpScript.setByte(object + kObjectMode, mode);
	_icpScript.setByte(object + kObjectCounters, 0);
	_icpScript.setByte(object + kObjectCounters + 2, 0);
	_icpScript.setByte(object + kObjectCounters + 3, 0);
}

// ICP host function 0x10
void XentarEngine::mapRedraw() {
	partyResetTrail();
	setDirtyFlags(kDirtyView);
	mapUpdateViewEnd();
}

/**
 * Put the party on an entrance of the map.
 *
 * ICP host functions 0x0F, and 0x13 when the script has already set the position
 *
 * @param keepPosition only use the limits of the entrance
 */
void XentarEngine::mapPlaceParty(uint entrance, bool keepPosition) {
	const uint16 src = getSequenceTable(5) + entrance * kEntranceSize;
	const uint16 hero = mapGetObject(0);

	if (!keepPosition) {
		_icpScript.setCommonVariable(kCommonMapViewX, _icpScript.getWord(src));
		_icpScript.setCommonVariable(kCommonMapViewY, _icpScript.getWord(src + 2));
		_icpScript.setWord(hero + kObjectX, _icpScript.getWord(src + kEntranceX) + _icpScript.getCommonWord(kCommonEntranceShiftX));
		_icpScript.setWord(hero + kObjectY, _icpScript.getWord(src + kEntranceY) + _icpScript.getCommonWord(kCommonEntranceShiftY));
		_icpScript.setByte(hero + kObjectDirection, _icpScript.getByte(src + kEntranceDirection));
	}

	for (uint i = 0; i < 3; ++i) {
		const uint16 object = mapGetObject(i);
		_icpScript.setWord(object + kObjectX, _icpScript.getWord(hero + kObjectX));
		_icpScript.setWord(object + kObjectY, _icpScript.getWord(hero + kObjectY));
		_icpScript.setByte(object + kObjectDirection, _icpScript.getByte(hero + kObjectDirection));
		_icpScript.setByte(object + kObjectState, _icpScript.getByte(object + kObjectState) & ~1);
	}

	partyResetTrail();

	// Left, top, right and bottom
	for (uint i = 0; i < 8; i += 2)
		_icpScript.setCommonVariable(kCommonMapLeft + i, _icpScript.getWord(src + kEntranceLimits + i));

	setDirtyFlags(kDirtyView);
	mapUpdateViewEnd();
}

/** The companions follow the last positions of the hero. Here they all are at the same place. */
void XentarEngine::partyResetTrail() {
	const uint16 hero = mapGetObject(0);

	// The original adds the position 9 times, so an older one is left at the end
	_partyTrail[kTrailSize - 1] = _partyTrail[1];
	for (uint i = 0; i < kTrailSize - 1; ++i) {
		_partyTrail[i].direction = _icpScript.getByte(hero + kObjectDirection);
		_partyTrail[i].x = _icpScript.getWord(hero + kObjectX);
		_partyTrail[i].y = _icpScript.getWord(hero + kObjectY);
	}
}

// ICP host function 0x87
void XentarEngine::mapUpdateViewEnd() {
	_icpScript.setCommonVariable(kCommonMapViewEndX, _icpScript.getCommonWord(kCommonMapViewX) + kMapViewWidth);
	_icpScript.setCommonVariable(kCommonMapViewEndY, _icpScript.getCommonWord(kCommonMapViewY) + kMapViewHeight);
}

// Forget the tiles already drawn, so that they all are drawn again
void XentarEngine::mapResetView() {
	memset(_shownTiles, 0xFF, sizeof(_shownTiles));
}

// Draw the tiles of the view that have changed. They come from the back buffer
void XentarEngine::mapDrawTiles() {
	const int left = _icpScript.getCommonWord(kCommonMapViewX);
	const int top = _icpScript.getCommonWord(kCommonMapViewY);
	const int mapWidth = _icpScript.getCommonWord(kCommonMapWidth);
	const int width = MIN<int>(MIN<int>(kMapViewWidth, mapWidth), _icpScript.getCommonWord(kCommonMapRight) + 1 - left);
	const int height = MIN<int>(MIN<int>(kMapViewHeight, _icpScript.getCommonWord(kCommonMapHeight)), _icpScript.getCommonWord(kCommonMapBottom) + 1 - top);

	for (int y = 0; y < kMapViewHeight; ++y) {
		for (int x = 0; x < kMapViewWidth; ++x) {
			// Outside of the map, the first tile is used
			uint16 tile = 0;
			if (x < width && y < height)
				tile = _icpScript.getWord(IcpScript::kMapStart + ((top + y) * mapWidth + left + x) * 2) & kTileMask;

			if (tile == _shownTiles[y][x])
				continue;
			if (tile >= kTileMax)
				error("XentarEngine::mapDrawTiles: Wrong tile %u", tile);

			_shownTiles[y][x] = tile;
			const Common::Point src(tile % kTilesPerRow * kTileSize, tile / kTilesPerRow * kTileSize);
			_mapTiles.blitFrom(_backBuffers[_backBuffer], Common::Rect(src.x, src.y, src.x + kTileSize, src.y + kTileSize),
				Common::Point(x * kTileSize, y * kTileSize));
		}
	}
}

// Position in the 3D view of a point of the flat one, in pixels
int XentarEngine::map3dGetX(int x, int y, int pivot) const {
	int origin = _mapTiles.w / 2;
	if (pivot)
		origin = pivot < 0 ? 0 : _mapTiles.w;

	const int distance = ABS(x - origin);
	const int newDistance = distance + distance * y / 512;
	return x < origin ? origin - newDistance : origin + newDistance;
}

// Choose the side that stays in place, so that the hero is visible
int XentarEngine::map3dGetPivot() const {
	const int kMargin = 16;

	if (!mapIs3d())
		return 0;

	const uint16 hero = _icpScript.getCommonWord(kCommonHero);
	const int x = (int16)(_icpScript.getWord(hero + kObjectX) - _icpScript.getCommonWord(kCommonMapViewX)) * kTileSize;
	const int y = (int16)(_icpScript.getWord(hero + kObjectY) - _icpScript.getCommonWord(kCommonMapViewY)) * kTileSize;
	const int newX = map3dGetX(x, y, 0);
	if (newX < kMargin)
		return kPivotLeft;

	return newX > _mapTiles.w - 2 * kMargin ? kPivotRight : 0;
}

// ICP host function 0xA9
void XentarEngine::map3dToggle() {
	const bool was3d = mapIs3d();
	if (was3d) {
		const int bottom = _icpScript.getCommonWord(kCommonMapHeight) - kMapViewHeight;
		if ((int16)_icpScript.getCommonWord(kCommonMapViewY) > bottom)
			_icpScript.setCommonVariable(kCommonMapViewY, bottom);
	}

	_mapPivot = 0;
	_icpScript.setCommonByte(kCommon3dMode, !was3d);
	setDirtyFlags(kDirtyScroll | kDirtyView | kDirtyTiles | kDirty3dView);
}

// Draw the tiles in perspective: the lines are wider and wider, on both sides of the pivot.
void XentarEngine::map3dDraw() {
	const int kUnit = 4096;
	const int origin = _mapTiles.w / 2 + _mapPivot * kTileSize;

	for (int y = 0; y < _mapTiles.h; ++y) {
		const byte *src = (const byte *)_mapTiles.getBasePtr(0, y);
		byte *dst = (byte *)_map3dTiles.getBasePtr(0, y);
		for (int step = -1; step <= 1; step += 2) {
			int srcX = step < 0 ? origin - 1 : origin;
			int error = 0;
			bool isRepeated = false;
			for (int x = srcX; x >= 0 && x < _mapTiles.w; x += step) {
				dst[x] = src[srcX];
				if (!isRepeated)
					error += y * 8;
				isRepeated = error >= kUnit;
				if (isRepeated)
					error -= kUnit;
				else
					srcX += step;
			}
		}
	}
}

/**
 * Copy the tiles to the picture where the characters are drawn. The fourth bit of the colors
 * isn't shown: it marks the pixels that are in front of the characters.
 */
void XentarEngine::mapPrepareView() {
	const byte kColorMask = 7;
	const Graphics::ManagedSurface &tiles = mapIs3d() ? _map3dTiles : _mapTiles;

	for (int y = 0; y < _mapTiles.h; ++y) {
		const byte *src = (const byte *)tiles.getBasePtr(0, y);
		byte *dst = (byte *)_mapView.getBasePtr(0, y);
		for (int x = 0; x < _mapTiles.w; ++x)
			dst[x] = src[x] & kColorMask;
	}
}

/** @return the position of an object in the view, in pixels */
Common::Point XentarEngine::mapGetObjectPosition(uint16 object) const {
	const int kHalfTile = kTileSize / 2;

	int x = (int16)(_icpScript.getWord(object + kObjectX) - _icpScript.getCommonWord(kCommonMapViewX)) * kTileSize;
	int y = (int16)(_icpScript.getWord(object + kObjectY) - _icpScript.getCommonWord(kCommonMapViewY)) * kTileSize;

	if (_icpScript.getByte(object + kObjectState) & 1) {
		uint direction = (_icpScript.getByte(object + kObjectDirection) & 6) / 2;
		const uint keys = _icpScript.getByte(object + kObjectKeys) & 15;
		if (keys && (_icpScript.getByte(object + kObjectFlags) & kObjectUseKeys))
			direction = kKeyDirections[keys];

		x += kDirectionOffsets[direction].x * kHalfTile;
		y += kDirectionOffsets[direction].y * kHalfTile;
	}

	return Common::Point(x, y);
}

// Draw the characters and the objects. The first ones are drawn last, in front of the others
void XentarEngine::mapDrawObjects() {
	for (int i = _icpScript.getCommonWord(kCommonObjectCount) - 1; i >= 0; --i) {
		const uint16 object = mapGetObject(i);
		const byte flags = _icpScript.getByte(object + kObjectFlags);
		if (!(flags & kObjectHidden) && (flags & kObjectVisible))
			mapDrawObject(object);
	}
}

void XentarEngine::mapDrawObject(uint16 object) {
	const byte kTransparentColor = 8;
	const byte kInFront = 8;	// bit of the tiles that hide the characters

	const Common::Point pos = mapGetObjectPosition(object);
	const uint16 data = mapGetObjectSequence(object);
	const uint rowSize = _icpScript.getWord(data);
	const Common::Rect view(_mapView.w, _mapView.h);
	const Graphics::ManagedSurface &tiles = mapIs3d() ? _map3dTiles : _mapTiles;

	// In the 3D view, the whole object moves, by 8 pixels at least
	int shift = 0;
	if (mapIs3d() && pos.y > 0) {
		const int x = MAX<int>(pos.x, 0);
		shift = ((map3dGetX(x, pos.y, _mapPivot) + 4) & ~7) - x;
	}

	const int width = _icpScript.getWord(object + kObjectWidth);
	const int height = _icpScript.getWord(object + kObjectHeight);
	for (int row = 0; row < height; ++row) {
		for (int column = 0; column < width; ++column) {
			const Common::Rect tileRect(Common::Point(pos.x + column * kTileSize, pos.y + row * kTileSize), kTileSize, kTileSize);
			Common::Rect rect = tileRect.findIntersectingRect(view);
			rect.translate(shift, 0);
			rect = rect.findIntersectingRect(view);
			if (rect.isEmpty())
				continue;

			const uint tile = _icpScript.getWord(data + 4 + (row * rowSize + column) * 2) & kTileMask;
			if (tile >= kTileMax)
				error("XentarEngine::mapDrawObject: Wrong tile %u", tile);

			const int srcX = tile % kTilesPerRow * kTileSize + rect.left - shift - tileRect.left;
			const int srcY = tile / kTilesPerRow * kTileSize + rect.top - tileRect.top;
			for (int y = 0; y < rect.height(); ++y) {
				const byte *src = (const byte *)_backBuffers[_backBuffer].getBasePtr(srcX, srcY + y);
				const byte *mask = (const byte *)tiles.getBasePtr(rect.left, rect.top + y);
				byte *dst = (byte *)_mapView.getBasePtr(rect.left, rect.top + y);
				for (int x = 0; x < rect.width(); ++x) {
					if (src[x] != kTransparentColor && !(mask[x] & kInFront))
						dst[x] = src[x];
				}
			}
		}
	}
}

void XentarEngine::mapCopyView(uint page) {
	getPage(page).blitFrom(_mapView, Common::Point(kMapViewX, kMapViewY));
}

void XentarEngine::mapScrollLeft() {
	const int x = (int16)_icpScript.getCommonWord(kCommonMapViewX);
	if (x > (int16)_icpScript.getCommonWord(kCommonMapLeft)) {
		_icpScript.setCommonVariable(kCommonMapViewX, x - 1);
		_mapPivot = 0;
	} else if (!_mapPivot) {
		_mapPivot = kPivotLeft;
	}
}

void XentarEngine::mapScrollRight() {
	const int x = (int16)_icpScript.getCommonWord(kCommonMapViewX);
	if (_mapPivot < 0) {
		_mapPivot = 0;
	} else if (x < (int16)_icpScript.getCommonWord(kCommonMapRight) + 1 - kMapViewWidth) {
		_icpScript.setCommonVariable(kCommonMapViewX, x + 1);
		_mapPivot = 0;
	} else if (!_mapPivot) {
		_mapPivot = kPivotRight;
	}
}

// ICP host function 0x7D
// Move the view by one tile when the hero is near its border. The 3D view can turn instead.
void XentarEngine::mapScrollView() {
	const int kMarginX = 8;
	const int kMarginY = 4;

	const uint16 hero = _icpScript.getCommonWord(kCommonHero);
	const byte keys = _icpScript.getCommonByte(kCommonHeroKeys);
	const int heroX = (int16)_icpScript.getWord(hero + kObjectX);
	const int heroY = (int16)_icpScript.getWord(hero + kObjectY);
	const int endX = (int16)_icpScript.getCommonWord(kCommonMapViewEndX);
	const int endY = (int16)_icpScript.getCommonWord(kCommonMapViewEndY);
	const int oldPivot = _mapPivot;
	const int pivot = map3dGetPivot();
	bool isMoved = false;

	for (byte key = kKeyRight; key; key >>= 1) {
		if (!(keys & key))
			continue;

		const int x = (int16)_icpScript.getCommonWord(kCommonMapViewX);
		const int y = (int16)_icpScript.getCommonWord(kCommonMapViewY);
		const bool canLeft = x > (int16)_icpScript.getCommonWord(kCommonMapLeft);
		const bool canRight = endX <= (int16)_icpScript.getCommonWord(kCommonMapRight);
		const bool isNearLeft = heroX - x <= kMarginX;
		const bool isNearRight = endX - heroX <= kMarginX;

		byte side = key;
		if (key == kKeyUp) {
			if (y > (int16)_icpScript.getCommonWord(kCommonMapTop) && heroY - y <= kMarginY) {
				_icpScript.setCommonVariable(kCommonMapViewY, y - 1);
				isMoved = true;
			}
			continue;
		} else if (key == kKeyDown) {
			if (endY <= (int16)_icpScript.getCommonWord(kCommonMapBottom) && endY - heroY <= kMarginY) {
				_icpScript.setCommonVariable(kCommonMapViewY, y + 1);
				isMoved = true;
				continue;
			}
			// In the 3D view, the hero also goes away from the center
			if (!pivot)
				continue;
			side = pivot > 0 ? kKeyRight : kKeyLeft;
		}

		if (side == kKeyRight) {
			if (canRight && (isNearRight || pivot > 0)) {
				mapScrollRight();
				isMoved = true;
			} else if (pivot >= 0 && !isNearLeft && pivot != _mapPivot) {
				_mapPivot = pivot;
				isMoved = true;
			}
		} else {
			if (canLeft && (isNearLeft || pivot < 0)) {
				mapScrollLeft();
				isMoved = true;
			} else if (pivot <= 0 && !isNearRight && pivot != _mapPivot) {
				_mapPivot = pivot;
				isMoved = true;
			}
		}
	}

	if (isMoved) {
		// The view moves by a whole tile, so the party does too
		for (uint i = 0; i < 3; ++i) {
			const uint16 object = hero + i * kObjectSize;
			_icpScript.setByte(object + kObjectState, _icpScript.getByte(object + kObjectState) & ~kStateHalfTile);
			_icpScript.setByte(object + kObjectDirection, _icpScript.getByte(object + kObjectDirection) ^ 1);
		}
		setDirtyFlags(kDirtyScroll);
	}
	if (_mapPivot != oldPivot)
		setDirtyFlags(kDirtyPivot);
}

// ICP host function 0x7F
// Show the objects at their new position, and wait until the next step.
void XentarEngine::screenUpdateMoves() {
	setDirtyFlags(kDirtyMoves);

	// The party is exactly on its tile
	for (uint i = 0; i < 3; ++i) {
		const uint16 state = mapGetObject(i) + kObjectState;
		_icpScript.setByte(state, _icpScript.getByte(state) & ~1);
	}

	screenUpdate();

	// The original waits after the drawing. Until the main loop runs, it copies all the tiles of a new view each time
	delay(_icpScript.getCommonWord(kCommonFrameDelay) + (_isNewView ? kWholeViewDuration : kViewDuration));
}

// ICP host functions 0xCF, 0xD0, 0x102 and 0x103
// @param key arrow that is enough when the hero has just used it, or 0
bool XentarEngine::heroIsFacing(byte direction, byte key) const {
	const uint16 hero = mapGetObject(0);
	return (_icpScript.getByte(hero + kObjectDirection) >> 1) == direction || (_icpScript.getByte(hero + kObjectKeys) & key);
}

// ICP host function 0xD1.
// The scripts use it to move the hero down, away from a place
void XentarEngine::heroStepBack() {
	const uint16 y = mapGetObject(0) + kObjectY;
	_icpScript.setWord(y, _icpScript.getWord(y) + 1);
	screenUpdateMoves();
}

// ICP host function 0x7E.
// Draw the parts of the screen that have changed
void XentarEngine::screenUpdate() {
	const uint flags = _icpScript.getCommonWord(kCommonDirtyFlags);

	_icpScript.setCommonByte(kCommonAnimPaused, 1);
	_anims.free();

	if (flags & (0xFF & ~kDirtyStatus))
		screenUpdateParts(flags);

	if (flags & (kDirtyStatus | kDirtyScreen))
		statusDrawPanel();

	if ((flags & kDirtyScreen) && !_icpScript.getCommonByte(kCommonNoFadeIn))
		palFadeIn();

	_icpScript.setCommonVariable(kCommonDirtyFlags, 0);
	_icpScript.setCommonByte(kCommonMessageFlags, 0);
}

// ICP host function 0x9C
// Show the part of the hidden page where the map is.
void XentarEngine::mapDissolveView() {
	screenDissolve(Common::Rect(kMapViewX, kMapViewY, kMapViewX + _mapView.w, kMapViewY + _mapView.h));
}

void XentarEngine::screenUpdateParts(uint flags) {
	const uint kNewView = kDirtyScroll | kDirtyView | kDirtyTiles;

	if (flags & kDirtyScreen) {
		palFadeOut();
		palSetCurrent();
		cursorHide();
		pageSelect(kPageVram);
		if (!_icpScript.getCommonByte(kCommonNoFrame)) {
			picDraw(_icpScript.getCommonWord(kCommonLanguage) == 'J' ? 0x187 : 0x182, kPaletteStore);
			copyArea(kPageHidden, Common::Point(), kPageVram, Common::Rect(_screen->w, _screen->h));
		}
		cursorRestore();
	}

	const bool hasMap = !_icpScript.getCommonByte(kCommonNoMapView) && !_icpScript.getCommonByte(kCommonNoFrame);
	if (hasMap && mapIs3d() && (flags & kDirty3dView)) {
		const int pivot = map3dGetPivot();
		if (pivot != _mapPivot) {
			_mapPivot = pivot;
			flags |= kDirtyPivot;
		}
	} else if (hasMap && ((flags & kDirtyScroll) || _icpScript.getCommonByte(kCommonHeroKeys))) {
		mapScrollView();
		flags = _icpScript.getCommonWord(kCommonDirtyFlags);
	}

	if (flags & kNewView) {
		mapUpdateViewEnd();
		mapDrawTiles();
		_isNewView = true;
	}
	if (mapIs3d() && (flags & (kNewView | kDirtyPivot))) {
		map3dDraw();
		_isNewView = true;
	}

	mapPrepareView();
	mapDrawObjects();

	cursorHide();
	if (!(flags & kDirtyScreen) && (flags & (kDirtyObjects | kDirtyTiles | (mapIs3d() ? kDirtyView : 0)))) {
		mapCopyView(kPageHidden);
		mapDissolveView();
	} else {
		// TODO: Without kDirtyScreen, only copy the tiles that have changed
		mapCopyView(kPageVram);
	}
	cursorRestore();
}

void XentarEngine::setDirtyFlags(uint flags) {
	_icpScript.setCommonVariable(kCommonDirtyFlags, _icpScript.getCommonWord(kCommonDirtyFlags) | flags);
}

// ICP host function 0x14
// Copy a part of the map to another place, for example to open a door.
void XentarEngine::mapCopyTiles(const Common::Rect &src, uint x, uint y) {
	const uint mapWidth = _icpScript.getCommonWord(kCommonMapWidth);

	for (int row = 0; row < src.height(); ++row) {
		const uint16 from = IcpScript::kMapStart + ((src.top + row) * mapWidth + src.left) * 2;
		const uint16 to = IcpScript::kMapStart + ((y + row) * mapWidth + x) * 2;
		for (int i = 0; i < src.width(); ++i)
			_icpScript.setWord(to + i * 2, _icpScript.getWord(from + i * 2));
	}

	setDirtyFlags(kDirtyMoves);
}

byte *XentarEngine::layersGet(uint16 variable, uint size) {
	Common::Array<byte> *block = getFarBlock(_icpScript.getCommonWord(variable));
	if (!block || block->size() < size)
		error("XentarEngine::layersGet: The tiles aren't allocated");

	return block->data();
}

// Draw the cells that have changed. As on the map, the place can hide the characters.
void XentarEngine::layersDraw(const Common::Point &pos, uint width, uint height) {
	const byte kTransparentColor = 8;
	const byte kInFront = 8;

	const uint size = width * height * kCellSize;
	const byte *tiles = layersGet(kCommonFightTiles, size);
	byte *shownTiles = layersGet(kCommonFightShownTiles, size);
	for (uint i = 0; i < width * height; ++i) {
		const byte *cell = tiles + i * kCellSize;
		if (!memcmp(cell, shownTiles + i * kCellSize, kCellSize))
			continue;

		const int left = pos.x + i % width * kTileSize;
		const int top = pos.y + i / width * kTileSize;
		for (uint layer = 0; layer < kLayerCount; ++layer) {
			uint tile = READ_LE_UINT16(cell + layer * 2);
			if (tile == kNoTile)
				continue;
			tile &= kTileMask;
			const uint place = READ_LE_UINT16(cell) & kTileMask;
			if (tile >= kTileMax || place >= kTileMax)
				error("XentarEngine::layersDraw: Wrong tile %u", tile);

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
	_screen->addDirtyRect(Common::Rect(pos, width * kTileSize, height * kTileSize));
	memcpy(shownTiles, tiles, size);
}

// Add the tiles of an object of the ending. The original doesn't check the bottom of the screen.
void XentarEngine::mapAddObject(byte *tiles, uint16 object) {
	const uint16 data = mapGetObjectSequence(object);
	const int width = _icpScript.getWord(data);
	const int height = _icpScript.getWord(data + 2);
	const int left = (int16)(_icpScript.getWord(object + kObjectX) - _icpScript.getCommonWord(kCommonMapViewX));
	const int top = (int16)(_icpScript.getWord(object + kObjectY) - _icpScript.getCommonWord(kCommonMapViewY));
	const int right = _icpScript.getCommonWord(kCommonMapViewEndX) - _icpScript.getCommonWord(kCommonMapViewX);
	if (top < 0)
		return;

	for (int y = 0; y < height && top + y < kScreenRows; ++y) {
		for (int x = MAX(-left, 0); x < width && left + x < right; ++x) {
			byte *cell = tiles + ((top + y) * kScreenColumns + left + x) * kCellSize;
			uint layer = 1;
			while (layer < kLayerCount - 1 && READ_LE_UINT16(cell + layer * 2) != kNoTile)
				++layer;
			WRITE_LE_UINT16(cell + layer * 2, _icpScript.getWord(data + 4 + (y * width + x) * 2));
		}
	}
}

// ICP host function 0xE6
// Draw the map and its objects on the whole screen, for the ending.
void XentarEngine::mapRedrawObjects() {
	const uint kTilesSize = kScreenColumns * kScreenRows * kCellSize;

	const uint flags = _icpScript.getCommonWord(kCommonDirtyFlags);
	if (flags & kDirtyObjects) {
		memset(layersGet(kCommonFightShownTiles, kTilesSize), 0xFF, kTilesSize);
		_icpScript.setCommonVariable(kCommonDirtyFlags, flags & ~kDirtyObjects);
	}

	byte *tiles = layersGet(kCommonFightTiles, kTilesSize);
	const uint mapWidth = _icpScript.getCommonWord(kCommonMapWidth);
	const uint16 map = IcpScript::kMapStart + (_icpScript.getCommonWord(kCommonMapViewY) * mapWidth + _icpScript.getCommonWord(kCommonMapViewX)) * 2;
	memset(tiles, 0xFF, kTilesSize);
	for (uint y = 0; y < kScreenRows; ++y) {
		for (uint x = 0; x < kScreenColumns; ++x)
			WRITE_LE_UINT16(tiles + (y * kScreenColumns + x) * kCellSize, _icpScript.getWord(map + (y * mapWidth + x) * 2));
	}

	for (int i = _icpScript.getCommonWord(kCommonObjectCount) - 1; i >= 0; --i) {
		const uint16 object = mapGetObject(i);
		const byte objectFlags = _icpScript.getByte(object + kObjectFlags);
		if (!(objectFlags & kObjectHidden) && (objectFlags & kObjectVisible))
			mapAddObject(tiles, object);
	}

	layersDraw(Common::Point(0, 0), kScreenColumns, kScreenRows);
	_icpScript.setCommonByte(kCommonAnimPaused, 1);
	_icpScript.setCommonByte(kCommonMessageFlags, 0);
}

} // End of namespace Xentar
