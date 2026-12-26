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
#include "common/textconsole.h"

#include "xentar/xentar.h"

namespace Xentar {

/** Part of the map on the screen, in tiles */
enum {
	kViewWidth = 36,
	kViewHeight = 15
};

/** Characters and objects of the map, in the memory of the scripts. The first three are the hero and the companions. */
enum {
	kObjectTable = 0x057A,
	kObjectSize = 18,
	kObjectMax = 32,

	kObjectX = 0,
	kObjectY = 2,
	kObjectWidth = 4,
	kObjectHeight = 6,
	kObjectDirection = 8,
	kObjectFlags = 9,		///< 0x80 when it is hidden
	kObjectSequence = 10,
	kObjectState = 16
};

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
	// TODO: Forget the tiles already on the screen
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

// ICP host function 0x4F. Load the characters and the objects of a map, with their animations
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

// ICP host function 0x0B. Prepare the table of the objects, from the data of the sequence
void XentarEngine::mapInitObjects() {
	// The offsets in the data start before the data
	const uint16 base = IcpScript::kSequenceStart - 0x28;
	const uint kTableCount = 7;

	for (uint i = 0; i < kTableCount; ++i)
		_icpScript.setCommonVariable(kCommonSequenceTables + i * 2, base + _icpScript.getWord(IcpScript::kSequenceStart + i * 2));

	const uint16 first = base + _icpScript.getWord(getSequenceTable(2));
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
		const uint16 index = _icpScript.getByte(object + kObjectSequence) * 8 + _icpScript.getByte(object + kObjectDirection);
		const byte number = _icpScript.getByte(getSequenceTable(1) + index);
		const uint16 data = base + _icpScript.getWord(getSequenceTable(0) + number * 2);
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

// ICP host function 0x0E
void XentarEngine::mapHideObject(uint index) {
	const uint16 flags = mapGetObject(index) + kObjectFlags;
	_icpScript.setByte(flags, _icpScript.getByte(flags) | 0x80);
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
 * ICP host function 0x0F
 */
void XentarEngine::mapPlaceParty(uint entrance) {
	const uint16 src = getSequenceTable(5) + entrance * kEntranceSize;
	const uint16 hero = mapGetObject(0);

	_icpScript.setCommonVariable(kCommonMapViewX, _icpScript.getWord(src));
	_icpScript.setCommonVariable(kCommonMapViewY, _icpScript.getWord(src + 2));
	_icpScript.setWord(hero + kObjectX, _icpScript.getWord(src + kEntranceX) + _icpScript.getCommonWord(kCommonEntranceShiftX));
	_icpScript.setWord(hero + kObjectY, _icpScript.getWord(src + kEntranceY) + _icpScript.getCommonWord(kCommonEntranceShiftY));
	_icpScript.setByte(hero + kObjectDirection, _icpScript.getByte(src + kEntranceDirection));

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
	_icpScript.setCommonVariable(kCommonMapViewEndX, _icpScript.getCommonWord(kCommonMapViewX) + kViewWidth);
	_icpScript.setCommonVariable(kCommonMapViewEndY, _icpScript.getCommonWord(kCommonMapViewY) + kViewHeight);
}

void XentarEngine::setDirtyFlags(uint flags) {
	_icpScript.setCommonVariable(kCommonDirtyFlags, _icpScript.getCommonWord(kCommonDirtyFlags) | flags);
}

} // End of namespace Xentar
