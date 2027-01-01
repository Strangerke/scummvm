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

#include "common/system.h"
#include "common/textconsole.h"

#include "xentar/map.h"
#include "xentar/xentar.h"

namespace Xentar {

/** How an object moves, in the lists of moves of a sequence */
enum ObjectMove {
	kMoveRestart = 0,
	kMoveIdle = 5,
	kMoveHero = 6,			// it follows the arrows of the player
	kMoveWait = 7,

	// In the lists only
	kMoveCompanion = 12,	// it follows the hero
	kMoveRandom = 14,
	kMoveCommand = 15,
	kMoveListEnd = 0xFF
};

/** Parameter of kMoveCommand. The lower ones are directions */
enum {
	kCommandShow = 8,
	kCommandHide = 9
};

/** Arrows for each ObjectMove, 0 when it isn't a direction */
static const byte kMoveKeys[] = { 0, 1, 2, 4, 8, 0, 0, 0, 5, 9, 6, 10, 0, 0, 0, 0 };

static const struct {
	int8 x;
	int8 y;
} kSteps[] = {
	{ 0, -1 }, { 0, 1 }, { -1, 0 }, { 1, 0 }
};

enum {
	kNoEvent = 0xFFFF,
	kPlaceEvents = 100,		// first event of the places of a sequence
	kCommandEvents = 200,	// first event of the commands of the player
	kFightEvent = 0xF0
};

static const uint kFileCommand = 12;	// in the panel: load and save

static const uint16 kTileSolid = 0x8000;	// flag of a tile of the map

/** Steps of the path to the place clicked by the player. The values below kPathDirections are directions, clockwise from the top */
enum {
	kPathDirections = 8,
	kPathTurn = 0xF0,		// end of the path, with twice the direction that the hero must look at
	kPathEnd = 0xFF
};

/** Cells of the map while the path is searched, or else the number of steps to the clicked place */
enum {
	kPathFree = 0xFE,
	kPathWall = 0xFF
};

// ICP host function 0xFE
void XentarEngine::mapStopWalk() {
	_icpScript.setCommonVariable(kCommonWalkKeys, 0);
	_icpScript.setCommonVariable(kCommonMouseWalkKeys, 0);
	mapClearPath();
}

// The next object or place gives its event, even if it is the same as before
void XentarEngine::mapForgetEvents() {
	_icpScript.setCommonVariable(kCommonLastTouched, kNoEvent);
	_icpScript.setCommonVariable(kCommonLastPlace, kNoEvent);
}

// ICP host function 0x8C
// Let the player walk until something happens.
// Returns the number of an object, a place (from kPlaceEvents), a command (from kCommandEvents), or kFightEvent
uint16 XentarEngine::mainLoop() {
	if (!_lastStepTime)
		_lastStepTime = _system->getMillis();

	if (_icpScript.getCommonByte(kCommonWaitRelease)) {
		inputWaitRelease();
		_icpScript.setCommonVariable(kCommonEvent, kNoEvent);
		mapStopWalk();
		_icpScript.setCommonByte(kCommonWaitRelease, 0);
	}

	mouseShow();

	// The drawing is included in the duration of a step
	uint stepDuration = MAX<uint>(_icpScript.getCommonWord(kCommonFrameDelay), kViewDuration);
	while (!shouldQuit()) {
		gameIdle();
		if (_icpScript.getCommonWord(kCommonDirtyFlags)) {
			const uint16 viewX = _icpScript.getCommonWord(kCommonMapViewX);
			const uint16 viewY = _icpScript.getCommonWord(kCommonMapViewY);
			screenUpdate();

			// The hero walks a whole tile when the view scrolls, instead of a half. The original isn't faster then,
			// because it has more to draw
			if (viewX != _icpScript.getCommonWord(kCommonMapViewX) || viewY != _icpScript.getCommonWord(kCommonMapViewY))
				stepDuration = MAX<uint>(_icpScript.getCommonWord(kCommonFrameDelay), kViewDuration) * 2;
		}

		mainLoopInput();
		if (mainLoopHasEvent())
			break;

		while ((_icpScript.getCommonWord(kCommonWalkKeys) || _icpScript.getCommonWord(kCommonMouseWalkKeys)) && _system->getMillis() - _lastStepTime < stepDuration && !shouldQuit())
			idle();

		if (_system->getMillis() - _lastStepTime < stepDuration)
			continue;
		_lastStepTime = _system->getMillis();
		stepDuration = MAX<uint>(_icpScript.getCommonWord(kCommonFrameDelay), kViewDuration);

		if (mainLoopStep())
			return kFightEvent;
		if (mainLoopHasEvent())
			break;
	}

	mouseHide();
	return _icpScript.getCommonWord(kCommonEvent);
}

// The same conditions as for the File command
bool XentarEngine::canSaveAutosaveCurrently() {
	return _isInMainLoop && !_icpScript.getCommonByte(kCommonHeroLocked) && !_icpScript.getCommonByte(kCommonStunnedSteps) &&
		(_icpScript.getCommonWord(kCommonEnabledCommands) & (1 << kFileCommand));
}

bool XentarEngine::mainLoopHasEvent() const {
	const int16 event = _icpScript.getCommonWord(kCommonEvent);
	if (event >= kCommandEvents)
		return !_icpScript.getCommonByte(kCommonHeroLocked) && !_icpScript.getCommonByte(kCommonStunnedSteps);

	return event >= 0;
}

/**
 * Move all the objects.
 *
 * @return true when a fight starts
 */
bool XentarEngine::mainLoopStep() {
	const uint kFightStep = 8;
	const uint kFightStepSlow = 5;

	const byte stunned = _icpScript.getCommonByte(kCommonStunnedSteps);
	if (stunned) {
		const byte half = _icpScript.getCommonByte(kCommonStunnedHalf);
		if (half)
			_icpScript.setCommonByte(kCommonStunnedSteps, stunned - 1);
		_icpScript.setCommonByte(kCommonStunnedHalf, half ^ 1);
		mapStopWalk();
	}

	_isNewView = false;

	// The hero ends its step first
	if (_icpScript.getByte(mapGetObject(0) + kObjectState) & kStateHalfTile) {
		mapUpdateObjects();
		return false;
	}

	// Without arrows, continue to the place clicked by the player
	static const byte kPathKeys[kPathDirections] = {
		kKeyUp, kKeyUp | kKeyRight, kKeyRight, kKeyDown | kKeyRight, kKeyDown, kKeyDown | kKeyLeft, kKeyLeft, kKeyUp | kKeyLeft
	};
	const byte step = _walkPath[_walkPathPos];
	if (_icpScript.getCommonWord(kCommonWalkKeys)) {
		_icpScript.setCommonVariable(kCommonMouseWalkKeys, 0);
	} else if (_icpScript.getCommonWord(kCommonMouseWalkKeys)) {
		_icpScript.setCommonVariable(kCommonWalkKeys, _icpScript.getCommonWord(kCommonMouseWalkKeys));
	} else if (step < kPathDirections) {
		_icpScript.setCommonVariable(kCommonWalkKeys, kPathKeys[step]);
		++_walkPathPos;
	} else if (step != kPathEnd) {
		_icpScript.setByte(mapGetObject(0) + kObjectDirection, step & 6);
		setDirtyFlags(kDirtyMoves);
	}

	mapUpdateObjects();
	_icpScript.setCommonVariable(kCommonWalkKeys, 0);

	int steps = (int16)_icpScript.getCommonWord(kCommonMouseWalkSteps);
	if (steps >= 0)
		_icpScript.setCommonVariable(kCommonMouseWalkSteps, --steps);
	if (!steps || !_icpScript.getCommonByte(kCommonHeroMoved))
		_icpScript.setCommonVariable(kCommonMouseWalkKeys, 0);

	if (!_icpScript.getCommonByte(kCommonHeroMoved) || _icpScript.getCommonByte(kCommonNoFights) ||
			_icpScript.getCommonByte(kCommonNoFightsItem) || _icpScript.getCommonByte(kCommonNoFightsSpell))
		return false;

	const uint placeType = _icpScript.getCommonWord(kCommonPlaceType);
	const uint repelSteps = _icpScript.getCommonWord(kCommonRepelSteps);
	if (placeType == 1 && repelSteps) {
		_icpScript.setCommonVariable(kCommonRepelSteps, repelSteps - 1);
		if (repelSteps > 1)
			return false;
		msgShowWait(IcpScript::getCommonPointer(kCommonRepelText));
	}

	const uint16 counter = _icpScript.getCommonWord(kCommonFightCounter) + (placeType == 2 ? kFightStepSlow : kFightStep);
	_icpScript.setCommonVariable(kCommonFightCounter, counter);
	return counter >= _icpScript.getCommonWord(kCommonFightLimit);
}

/** Read the arrows, and let the player choose a command of the panel */
void XentarEngine::mainLoopInput() {
	_icpScript.setCommonByte(kCommonHeroSearch, 0);

	// The arrows move the hero when the selected area is the map, or else the selection
	uint flags = kMenuPollOnce | kMenuCancel;
	if (menuGetSelection() > 0)
		flags |= kMenuHorizontal | kMenuVertical;

	uint key = menuRun(IcpScript::getCommonPointer(kCommonAreaRects), flags, _icpScript.getCommonWord(kCommonEnabledCommands),
		0xFFFE, (int16)_icpScript.getCommonWord(kCommonPanelSelection));
	const int area = menuGetSelection();
	_icpScript.setCommonVariable(kCommonPanelSelection, area);
	if (takeClicks(_middleClicks))
		key |= kMenuMiddleClick;
	if (area >= 8)
		_icpScript.setCommonVariable(kCommonLastCommand, area);

	const byte kKeyCancel = 0x60;	// Space or Escape
	const uint kClicks = kMenuLeftClick | kMenuRightClick;
	if (key & (kClicks | kKeyReturn | kKeyArrows)) {
		_icpScript.setCommonByte(kCommonNoPlaceEvent, 0);
		mapForgetEvents();
	}

	if (key & kKeyCancel) {
		// Switch between the map and the commands
		int selection = 0;
		if (area <= 0) {
			selection = (int16)_icpScript.getCommonWord(kCommonLastCommand);
			if (selection <= 0)
				selection = 1;
		}
		_icpScript.setCommonVariable(kCommonPanelSelection, selection);
		menuSetSelection(selection);
	} else if (key & (kKeyReturn | kClicks | kMenuMiddleClick)) {
		if (area > 0) {
			_icpScript.setCommonVariable(kCommonEvent, area + kCommandEvents);
		} else if (key & kKeyReturn) {
			if (!area) {
				_icpScript.setCommonByte(kCommonHeroSearch, 1);
				mapForgetEvents();
			}
		} else if (_icpScript.getCommonWord(kCommonMouseWalkKeys)) {
			// A click stops the hero
			_icpScript.setCommonVariable(kCommonMouseWalkKeys, 0);
		} else if (!area) {
			mapHandleClick(key);
			mapForgetEvents();
		}
	} else if ((key & kKeyArrows) && area <= 0) {
		_icpScript.setCommonVariable(kCommonWalkKeys, key);
		mapClearPath();
	}
}

void XentarEngine::mapClearPath() {
	_walkPathPos = 0;
	_walkPath[0] = kPathEnd;
}

/** Find the arrows that go the nearest to a place, and for how many steps */
static byte findWalkKeys(int dx, int dy, int &steps) {
	// From the slope
	static const struct {
		uint16 slope;
		uint16 factor;
	} kDiagonals[] = {
		{ 0x94, 0x29D }, { 0xC4, 0x200 }, { 0x100, 0x1A5 }, { 0x14E, 0x16A }, { 0x1BB, 0x143 }, { 0x26A, 0x128 }
	};
	const uint kSlopeMin = 0x6A;
	const uint kSlopeMax = 0x26A;

	// The hero fills two tiles in each direction
	if (dx == 1)
		dx = 0;
	if (dy == 1)
		dy = 0;

	const byte horizontal = !dx ? 0 : (dx < 0) ? kKeyLeft : kKeyRight;
	const byte vertical = !dy ? 0 : (dy < 0) ? kKeyUp : kKeyDown;
	dx = ABS(dx);
	dy = ABS(dy);

	const uint slope = dx ? (dy << 8) / dx : kSlopeMax + 1;
	if (slope < kSlopeMin) {
		steps = dx * 2;
		return horizontal;
	}
	if (slope > kSlopeMax) {
		steps = dy * 2;
		return vertical;
	}

	uint i = 0;
	while (slope > kDiagonals[i].slope)
		++i;
	steps = (kDiagonals[i].factor * dy) >> 8;
	return horizontal | vertical;
}

// The left button finds a path. The right one walks until something stops the hero,
// and the middle one only for the distance of the click.
void XentarEngine::mapHandleClick(uint buttons) {
	mapClearPath();

	const uint column = mapScreenToColumn(_mousePos);
	const uint row = CLIP<int>(((_mousePos.y - kMapViewY) >> 4) + _icpScript.getCommonWord(kCommonMapViewY),
		_icpScript.getCommonWord(kCommonMapTop), _icpScript.getCommonWord(kCommonMapBottom));

	const uint16 hero = mapGetObject(0);
	int steps;
	byte keys = findWalkKeys((int)column - _icpScript.getWord(hero + kObjectX), (int)row - _icpScript.getWord(hero + kObjectY), steps);

	if (buttons & kMenuLeftClick) {
		mapWalkTo(column, row);
		if (_walkPath[0] < kPathDirections)
			keys = 0;
	} else if (buttons & kMenuRightClick) {
		steps = -1;
	}

	_icpScript.setCommonVariable(kCommonMouseWalkKeys, keys);
	_icpScript.setCommonVariable(kCommonMouseWalkSteps, steps);
}

uint XentarEngine::mapScreenToColumn(const Common::Point &pos) const {
	int x = pos.x - kMapViewX;
	if (_icpScript.getCommonByte(kCommon3dMode)) {
		// The rows are larger at the bottom of the view
		const int width = ((pos.y - kMapViewY) >> 3) + 64;
		const int pivot = !_mapPivot ? _mapTiles.w / 2 : (_mapPivot > 0) ? _mapTiles.w : 0;
		x = pivot + (x - pivot) * 64 / width;
	}

	return CLIP<int>((x >> 4) + _icpScript.getCommonWord(kCommonMapViewX),
		_icpScript.getCommonWord(kCommonMapLeft), _icpScript.getCommonWord(kCommonMapRight));
}

bool XentarEngine::mapIsHeroAt(uint column, uint row) const {
	const uint16 hero = mapGetObject(0);
	return column == _icpScript.getWord(hero + kObjectX) && row == _icpScript.getWord(hero + kObjectY);
}

// Return 0 when the hero can't stand there, or 2 where something happens.
uint XentarEngine::mapGetCellCost(uint column, uint row) const {
	if (column < _icpScript.getCommonWord(kCommonMapLeft) || column > _icpScript.getCommonWord(kCommonMapRight) ||
			row < _icpScript.getCommonWord(kCommonMapTop) || row > _icpScript.getCommonWord(kCommonMapBottom))
		return 0;

	const uint16 tile = IcpScript::kMapStart + ((row + 1) * _icpScript.getCommonWord(kCommonMapWidth) + column) * 2;
	if ((_icpScript.getWord(tile) | _icpScript.getWord(tile + 2)) & kTileSolid)
		return 0;

	// The original uses a wrong direction here, so accept them all
	return mapFindPlace(column, row, 0x0F) != kNoEvent ? 2 : 1;
}

// Walk to a place, or else to the best one near it
void XentarEngine::mapWalkTo(uint column, uint row) {
	// With the direction that the hero must look at, to be in front of the clicked place
	static const struct {
		int8 x;
		int8 y;
		int8 direction;
	} kPlaces[] = {
		{ 0, 0, -1 },
		{ 0, 1, kDirectionUp }, { 0, 2, kDirectionUp }, { -1, 1, -1 }, { 1, 1, -1 },
		{ 0, -1, kDirectionDown }, { 0, -2, kDirectionDown }, { 1, 0, kDirectionLeft }, { -1, 0, kDirectionRight },
		{ 1, -1, -1 }, { -1, -1, -1 }, { 2, 0, kDirectionLeft }, { -2, 0, kDirectionRight }
	};

	if (mapIsHeroAt(column, row))
		return;

	uint best = 0;
	uint bestCost = 0;
	for (uint i = 0; i < ARRAYSIZE(kPlaces); ++i) {
		const uint cost = mapGetCellCost(column + kPlaces[i].x, row + kPlaces[i].y);
		if (cost > bestCost) {
			best = i;
			bestCost = cost;
			if (!i)
				break;
		}
	}
	if (!bestCost)
		return;

	column += kPlaces[best].x;
	row += kPlaces[best].y;
	const byte lastStep = (kPlaces[best].direction < 0) ? kPathEnd : (kPathTurn | (kPlaces[best].direction * 2));
	if (mapIsHeroAt(column, row))
		_walkPath[0] = lastStep;
	else
		mapFindPath(column, row, lastStep);
}

// Give to each cell its distance from the place, until the hero is reached. The path then goes down
// from the hero to the place. There is none when it's too far.
void XentarEngine::mapFindPath(uint column, uint row, byte lastStep) {
	const uint kBorder = 2;		// rows of walls above and below the map
	const uint width = _icpScript.getCommonWord(kCommonMapWidth);
	const uint height = _icpScript.getCommonWord(kCommonMapHeight) - 1;
	const uint16 hero = mapGetObject(0);
	const uint start = (_icpScript.getWord(hero + kObjectY) + kBorder) * width + _icpScript.getWord(hero + kObjectX);

	// In the order of kPathKeys
	const int offsets[kPathDirections] = {
		-(int)width, 1 - (int)width, 1, (int)width + 1, (int)width, (int)width - 1, -1, -(int)width - 1
	};

	// The clicked row can be one of the two after the last one
	Common::Array<byte> cells((height + kBorder * 2 + 1) * width, kPathWall);
	for (uint y = 0; y < height; ++y) {
		for (uint x = 0; x < width - 1; ++x) {
			const uint16 tile = IcpScript::kMapStart + ((y + 1) * width + x) * 2;
			if (!((_icpScript.getWord(tile) | _icpScript.getWord(tile + 2)) & kTileSolid))
				cells[(y + kBorder) * width + x] = kPathFree;
		}
	}

	Common::Array<uint> current;
	current.push_back((row + kBorder) * width + column);
	cells[current[0]] = 0;

	for (uint distance = 1; distance <= kWalkPathMax; ++distance) {
		Common::Array<uint> next;
		for (uint i = 0; i < current.size(); ++i) {
			for (uint direction = 0; direction < kPathDirections; ++direction) {
				const uint cell = current[i] + offsets[direction];
				if (cell == start) {
					mapBuildPath(cells, offsets, start, distance, lastStep);
					return;
				}
				if (cells[cell] != kPathWall && cells[cell] > distance) {
					cells[cell] = distance;
					next.push_back(cell);
				}
			}
		}
		current = next;
	}
}

void XentarEngine::mapBuildPath(const Common::Array<byte> &cells, const int *offsets, uint cell, uint distance, byte lastStep) {
	// The straight directions first
	static const byte kOrder[kPathDirections] = { 0, 2, 4, 6, 1, 3, 5, 7 };

	uint count = 0;
	while (distance--) {
		for (uint i = 0; i < kPathDirections; ++i) {
			const uint next = cell + offsets[kOrder[i]];
			if (cells[next] == distance) {
				_walkPath[count++] = kOrder[i];
				cell = next;
				break;
			}
		}
	}
	_walkPath[count] = lastStep;
}


// ICP host function 0x0C
// Do one step of all the objects.
uint16 XentarEngine::mapUpdateObjects() {
	const uint kAnimSteps = 8;

	const byte steps = (_icpScript.getCommonByte(kCommonAnimSteps) + 1) % kAnimSteps;
	_icpScript.setCommonByte(kCommonAnimSteps, steps);
	_icpScript.setCommonByte(kCommonAnimStep, steps ? 0 : 1);

	for (uint16 object = mapGetObject(0); object < _icpScript.getCommonWord(kCommonObjectsEnd); object += kObjectSize) {
		const byte flags = _icpScript.getByte(object + kObjectFlags);
		if ((flags & kObjectHidden) || !(flags & kObjectActive))
			continue;

		if (flags & kObjectUseKeys) {
			_icpScript.setCommonVariable(kCommonHero, object);
			const uint16 x = _icpScript.getWord(object + kObjectX);
			const uint16 y = _icpScript.getWord(object + kObjectY);
			const byte state = _icpScript.getByte(object + kObjectState);

			mapMoveObject(object);

			const bool moved = x != _icpScript.getWord(object + kObjectX) || y != _icpScript.getWord(object + kObjectY) ||
				((state ^ _icpScript.getByte(object + kObjectState)) & kStateHalfTile);
			_icpScript.setCommonByte(kCommonHeroMoved, moved);
			if (_icpScript.getCommonByte(kCommonHeroLocked))
				mapCheckEvents(object);
		} else {
			mapMoveObject(object);
		}

		setDirtyFlags(kDirtyMoves);
	}

	return _icpScript.getCommonWord(kCommonEvent);
}

/**
 * Do the second half of a step.
 *
 * @return true when the object can start another one
 */
bool XentarEngine::mapEndMove(uint16 object) {
	const byte state = _icpScript.getByte(object + kObjectState);
	if (!(state & (kStateHalfTile | kStateHalfStep)))
		return true;

	_icpScript.setByte(object + kObjectState, state & ~(kStateHalfTile | kStateHalfStep));
	_icpScript.setByte(object + kObjectDirection, _icpScript.getByte(object + kObjectDirection) ^ 1);
	return _icpScript.getCommonByte(kCommonNoFrame) != 0;
}

/** Do the current move of an object, or the next one of its list */
void XentarEngine::mapMoveObject(uint16 object) {
	if (!mapEndMove(object))
		return;

	if (!_icpScript.getByte(object + kObjectMoveCount)) {
		const uint16 list = kSequenceBase + _icpScript.getWord(getSequenceTable(2) + _icpScript.getByte(object + kObjectMode) * 2);
		byte pos = _icpScript.getByte(object + kObjectScriptPos);
		byte value = _icpScript.getByte(list + pos);
		if (value == kMoveListEnd && pos) {
			pos = 0;
			value = _icpScript.getByte(list);
		}
		if (value == kMoveListEnd) {
			_icpScript.setByte(object + kObjectScriptPos, 0);
			return;
		}
		_icpScript.setByte(object + kObjectScriptPos, pos + 1);

		const byte param = value & 15;
		byte move = value >> 4;
		if (move == kMoveCommand) {
			const byte flags = _icpScript.getByte(object + kObjectFlags);
			if (param < kCommandShow)
				_icpScript.setByte(object + kObjectDirection, param);
			else if (param == kCommandShow)
				_icpScript.setByte(object + kObjectFlags, flags | kObjectVisible);
			else if (param == kCommandHide)
				_icpScript.setByte(object + kObjectFlags, flags & ~kObjectVisible);
			return;
		}

		if (move == kMoveCompanion) {
			if (param + 1 >= kTrailSize)
				error("XentarEngine::mapMoveObject: Wrong distance %u", param);

			const TrailStep &step = _partyTrail[param + 1];
			_icpScript.setByte(object + kObjectDirection, step.direction);
			_icpScript.setWord(object + kObjectX, step.x);
			_icpScript.setWord(object + kObjectY, step.y);
			_icpScript.setByte(object + kObjectState, _icpScript.getByte(_icpScript.getCommonWord(kCommonHero) + kObjectState));
			return;
		}

		if (move == kMoveRandom)
			move = _random.getRandomNumber(3) + 1;

		_icpScript.setByte(object + kObjectMove, move);
		_icpScript.setByte(object + kObjectMoveCount, param ? param : 1);
	}

	if (object == _icpScript.getCommonWord(kCommonHero))
		_icpScript.setCommonByte(kCommonHeroStep, 1);

	const byte count = _icpScript.getByte(object + kObjectMoveCount);
	if (count != 15)
		_icpScript.setByte(object + kObjectMoveCount, count - 1);

	const byte move = _icpScript.getByte(object + kObjectMove) & 15;
	const uint16 state = object + kObjectState;
	byte keys = kMoveKeys[move];
	// The characters of the demo go up instead of down. Its recorded keys need it
	if (isDemo() && (keys & kKeyDown))
		keys ^= kKeyUp | kKeyDown;

	if (keys) {
		mapMoveKeys(object, keys);
	} else if (move == kMoveHero) {
		mapMoveHero(object);
	} else if (move == kMoveIdle || move == kMoveWait) {
		if (move == kMoveIdle && (_icpScript.getCommonByte(kCommonFastAnim) ||
				(_icpScript.getCommonByte(kCommonAnimStep) && (isDemo() || (_icpScript.getByte(state) & kStateAnimated)))))
			_icpScript.setByte(object + kObjectDirection, _icpScript.getByte(object + kObjectDirection) ^ 1);
		if (!isDemo())
			_icpScript.setByte(state, _icpScript.getByte(state) ^ kStateHalfStep);
	} else {
		_icpScript.setByte(object + kObjectScriptPos, 0);
		_icpScript.setByte(object + kObjectMoveCount, 0);
	}
}

void XentarEngine::mapMoveHero(uint16 object) {
	_partyTrail[0].direction = _icpScript.getByte(object + kObjectDirection);
	_partyTrail[0].x = _icpScript.getWord(object + kObjectX);
	_partyTrail[0].y = _icpScript.getWord(object + kObjectY);

	bool moved = false;
	if (!_icpScript.getCommonByte(kCommonHeroLocked)) {
		const bool checkPlace = !_icpScript.getCommonByte(kCommonNoPlaceEvent);
		const byte keys = _icpScript.getCommonWord(kCommonWalkKeys) & kKeyArrows;
		if (keys) {
			_icpScript.setByte(object + kObjectKeys, 0);
			_icpScript.setByte(object + kObjectState, _icpScript.getByte(object + kObjectState) & ~kStateHalfTile);
			moved = mapMoveKeys(object, keys);
			_icpScript.setCommonByte(kCommonHeroKeys, _icpScript.getByte(object + kObjectKeys));
			if (moved || checkPlace)
				mapCheckEvents(object);
		} else if (checkPlace) {
			mapCheckPlace(object);
		}
	}

	if (moved || _icpScript.getCommonByte(kCommonFastAnim))
		_icpScript.setByte(object + kObjectDirection, _icpScript.getByte(object + kObjectDirection) ^ 1);

	for (uint i = kTrailSize - 1; i > 0; --i)
		_partyTrail[i] = _partyTrail[i - 1];
	_icpScript.setCommonVariable(kCommonWalkKeys, 0);
}

bool XentarEngine::mapIsInLimits(uint16 object, uint direction) const {
	const int x = (int16)_icpScript.getWord(object + kObjectX);
	const int y = (int16)_icpScript.getWord(object + kObjectY);

	// Only the sides of the whole map stop the characters of the demo
	if (isDemo()) {
		const Common::Point next(x + kSteps[direction].x, y + kSteps[direction].y);
		return next.x >= 0 && next.y >= 0 && next.x < _icpScript.getCommonWord(kCommonMapWidth) &&
			next.y < _icpScript.getCommonWord(kCommonMapHeight);
	}

	switch (direction) {
	case kDirectionUp:
		return y > (int16)_icpScript.getCommonWord(kCommonMapTop);
	case kDirectionDown:
		return y < (int16)_icpScript.getCommonWord(kCommonMapBottom) - 1;
	case kDirectionLeft:
		return x > (int16)_icpScript.getCommonWord(kCommonMapLeft);
	default:
		return x < (int16)_icpScript.getCommonWord(kCommonMapRight) - 1;
	}
}

/** @return the number of the first object at the same place, or -1 */
int XentarEngine::mapFindTouched(uint16 object) const {
	// The hero and the companions don't stop each other
	const uint kPartySize = 3;

	const uint x = _icpScript.getWord(object + kObjectX);
	const uint y = _icpScript.getWord(object + kObjectY);
	const uint right = x + _icpScript.getWord(object + kObjectWidth);
	const uint bottom = y + _icpScript.getWord(object + kObjectHeight);

	uint number = (object < mapGetObject(kPartySize)) ? kPartySize : 0;
	for (; mapGetObject(number) < _icpScript.getCommonWord(kCommonObjectsEnd); ++number) {
		const uint16 other = mapGetObject(number);
		const byte flags = _icpScript.getByte(other + kObjectFlags);
		if (other == object || (flags & kObjectHidden) || !(flags & kObjectVisible))
			continue;

		const uint otherX = _icpScript.getWord(other + kObjectX);
		const uint otherY = _icpScript.getWord(other + kObjectY);
		if (otherX < right && otherX + _icpScript.getWord(other + kObjectWidth) > x &&
				otherY < bottom && otherY + _icpScript.getWord(other + kObjectHeight) > y)
			return number;
	}

	return -1;
}

bool XentarEngine::mapIsBlocked(uint16 object) const {
	const uint kFirstFreeObject = 12;	// without the frame of the screen

	// Only the feet of the characters are stopped by the tiles
	const uint row = _icpScript.getWord(object + kObjectY) + _icpScript.getWord(object + kObjectHeight) - 1;
	const uint first = row * _icpScript.getCommonWord(kCommonMapWidth) + _icpScript.getWord(object + kObjectX);
	const uint width = _icpScript.getWord(object + kObjectWidth);
	for (uint i = 0; i < width; ++i) {
		if (_icpScript.getWord(IcpScript::kMapStart + (first + i) * 2) & kTileSolid)
			return true;
	}

	if (mapFindTouched(object) < 0)
		return false;

	return !_icpScript.getCommonByte(kCommonNoFrame) || object < mapGetObject(kFirstFreeObject);
}

/** Move an object if the place is free */
bool XentarEngine::mapTryMove(uint16 object, int dx, int dy) {
	const uint16 x = _icpScript.getWord(object + kObjectX);
	const uint16 y = _icpScript.getWord(object + kObjectY);
	_icpScript.setWord(object + kObjectX, x + dx);
	_icpScript.setWord(object + kObjectY, y + dy);
	if (!mapIsBlocked(object))
		return true;

	_icpScript.setWord(object + kObjectX, x);
	_icpScript.setWord(object + kObjectY, y);
	return false;
}

void XentarEngine::mapEndStep(uint16 object, byte keys) {
	_icpScript.setByte(object + kObjectKeys, keys);
	_icpScript.setByte(object + kObjectState, _icpScript.getByte(object + kObjectState) | kStateAnimated | kStateHalfTile);
}

bool XentarEngine::mapMoveStraight(uint16 object, uint direction) {
	_icpScript.setByte(object + kObjectDirection, (_icpScript.getByte(object + kObjectDirection) & 1) | (direction * 2));
	if (!mapIsInLimits(object, direction))
		return false;

	const int dx = kSteps[direction].x;
	const int dy = kSteps[direction].y;
	if (mapTryMove(object, dx, dy)) {
		mapEndStep(object, 1 << direction);
		return true;
	}

	// The hero goes around the corners, except where something happens
	if ((_icpScript.getByte(object + kObjectFlags) & kObjectUseKeys) && mapGetPlaceEvent(object) == kNoEvent) {
		const uint firstSide = (direction < kDirectionLeft) ? kDirectionLeft : kDirectionUp;
		for (uint side = firstSide; side < firstSide + 2; ++side) {
			if (!mapIsInLimits(object, side) || !mapTryMove(object, kSteps[side].x, kSteps[side].y))
				continue;

			if (mapTryMove(object, dx, dy)) {
				mapEndStep(object, (1 << direction) | (1 << side));
				return true;
			}

			_icpScript.setWord(object + kObjectX, _icpScript.getWord(object + kObjectX) - kSteps[side].x);
			_icpScript.setWord(object + kObjectY, _icpScript.getWord(object + kObjectY) - kSteps[side].y);
		}
	}

	_icpScript.setByte(object + kObjectKeys, 0);
	return false;
}

bool XentarEngine::mapMoveDiagonal(uint16 object, uint vertical, uint horizontal) {
	// The object only turns when it looks at the opposite side
	const byte oldDirection = _icpScript.getByte(object + kObjectDirection);
	const uint direction = (oldDirection & 6) / 2;
	if (direction != vertical && direction != horizontal)
		_icpScript.setByte(object + kObjectDirection, (oldDirection & 1) | (vertical * 2));
	else
		_icpScript.setByte(object + kObjectDirection, oldDirection & 7);

	if (!mapIsInLimits(object, vertical) || !mapIsInLimits(object, horizontal) ||
			!mapTryMove(object, kSteps[horizontal].x, kSteps[vertical].y))
		return false;

	mapEndStep(object, (1 << vertical) | (1 << horizontal));
	return true;
}

/** Move an object by one tile. Two opposite arrows do nothing. */
bool XentarEngine::mapMoveKeys(uint16 object, byte keys) {
	const byte kVertical = kKeyUp | kKeyDown;
	const byte kHorizontal = kKeyLeft | kKeyRight;

	if ((keys & kVertical) == kVertical)
		keys &= ~kVertical;
	if ((keys & kHorizontal) == kHorizontal)
		keys &= ~kHorizontal;
	if (!keys)
		return false;

	const uint vertical = (keys & kKeyUp) ? kDirectionUp : kDirectionDown;
	const uint horizontal = (keys & kKeyLeft) ? kDirectionLeft : kDirectionRight;

	bool moved;
	if ((keys & kVertical) && (keys & kHorizontal))
		moved = mapMoveDiagonal(object, vertical, horizontal);
	else
		moved = mapMoveStraight(object, (keys & kVertical) ? vertical : horizontal);

	if (moved || _icpScript.getCommonByte(kCommonFastAnim))
		_icpScript.setByte(object + kObjectDirection, _icpScript.getByte(object + kObjectDirection) ^ 1);

	return moved;
}

/** @return the event of the place where an object is, or kNoEvent */
uint16 XentarEngine::mapGetPlaceEvent(uint16 object) const {
	const byte directions = 1 << ((_icpScript.getByte(object + kObjectDirection) & 6) / 2);
	return mapFindPlace(_icpScript.getWord(object + kObjectX), _icpScript.getWord(object + kObjectY), directions);
}

/** @return the event for a hero that looks at one of these directions, a bit for each one */
uint16 XentarEngine::mapFindPlace(uint x, uint y, byte directions) const {
	const uint kSequencePlaceSize = 10;
	const uint kScriptPlaceSize = 6;

	// Places of the sequence: left, top, right, bottom, then the number
	for (uint16 place = getSequenceTable(4); _icpScript.getWord(place) != 0xFFFF; place += kSequencePlaceSize) {
		if (x >= _icpScript.getWord(place) && x <= _icpScript.getWord(place + 4) &&
				y >= _icpScript.getWord(place + 2) && y <= _icpScript.getWord(place + 6))
			return _icpScript.getWord(place + 8) + kPlaceEvents;
	}

	// Places of the script: the same in bytes, with a bit for each direction before the event
	uint16 place = _icpScript.getCommonWord(kCommonPlaces);
	if (!place)
		return kNoEvent;

	for (; _icpScript.getByte(place) != 0xFF; place += kScriptPlaceSize) {
		if ((x & 0xFF) >= _icpScript.getByte(place) && (x & 0xFF) <= _icpScript.getByte(place + 2) &&
				(y & 0xFF) >= _icpScript.getByte(place + 1) && (y & 0xFF) <= _icpScript.getByte(place + 3) &&
				(_icpScript.getByte(place + 4) & directions))
			return _icpScript.getByte(place + 5);
	}

	return kNoEvent;
}

/**
 * The zones give the enemies of the random fights.
 *
 * @return the number of the first zone where the hero is, or 0xFFFF
 */
uint16 XentarEngine::mapFindZone() const {
	const uint kZoneSize = 10;

	const uint16 hero = mapGetObject(0);
	const int16 x = _icpScript.getWord(hero + kObjectX);
	const int16 y = _icpScript.getWord(hero + kObjectY);

	// Left, top, right, bottom, then the number
	for (uint16 zone = getSequenceTable(6); _icpScript.getWord(zone) != 0xFFFF; zone += kZoneSize) {
		if (x >= (int16)_icpScript.getWord(zone) && x <= (int16)_icpScript.getWord(zone + 4) &&
				y >= (int16)_icpScript.getWord(zone + 2) && y <= (int16)_icpScript.getWord(zone + 6))
			return _icpScript.getWord(zone + 8);
	}

	return 0xFFFF;
}

/** Set the event of the place where the hero is, unless it was already there */
void XentarEngine::mapCheckPlace(uint16 object) {
	const uint16 event = mapGetPlaceEvent(object);
	const bool isNew = event != _icpScript.getCommonWord(kCommonLastPlace);
	_icpScript.setCommonVariable(kCommonLastPlace, event);
	_icpScript.setCommonVariable(kCommonEvent, isNew ? event : (uint16)kNoEvent);
}

/** The same, but first for the object in front of the hero */
void XentarEngine::mapCheckEvents(uint16 object) {
	const uint direction = (_icpScript.getByte(object + kObjectDirection) & 6) / 2;
	const uint16 x = _icpScript.getWord(object + kObjectX);
	const uint16 y = _icpScript.getWord(object + kObjectY);

	_icpScript.setWord(object + kObjectX, x + kSteps[direction].x);
	_icpScript.setWord(object + kObjectY, y + kSteps[direction].y);
	const uint16 touched = mapFindTouched(object);
	_icpScript.setWord(object + kObjectX, x);
	_icpScript.setWord(object + kObjectY, y);

	const bool isNew = touched != _icpScript.getCommonWord(kCommonLastTouched);
	_icpScript.setCommonVariable(kCommonLastTouched, touched);
	if (isNew && touched != kNoEvent)
		_icpScript.setCommonVariable(kCommonEvent, touched);
	else
		mapCheckPlace(object);
}

} // End of namespace Xentar
