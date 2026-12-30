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

#ifndef XENTAR_MAP_H
#define XENTAR_MAP_H

#include "xentar/icpscript.h"

namespace Xentar {

/** Pictures of the map, in the back buffer */
enum {
	kTileSize = 16,
	kTilesPerRow = 40,
	kTileMax = 1000,
	kTileMask = 0x0FFF,

	kMapViewX = 32,			///< position of the view on the screen
	kMapViewY = 40
};

/** Side of the 3D view that stays in place, when the hero is too far from the center. 0 = the center */
enum {
	kPivotLeft = -18,
	kPivotRight = 16
};

/** In the fights and the ending, the tiles have 4 layers: the place, then up to 3 characters */
enum {
	kLayerCount = 4,
	kCellSize = kLayerCount * 2,

	kNoTile = 0xFFFF,

	kScreenColumns = 40,	///< of the map of the ending
	kScreenRows = 25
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
	kObjectFlags = 9,
	kObjectSequence = 10,
	kObjectMode = 11,
	kObjectCounters = 12,
	kObjectScriptPos = 12,
	kObjectMove = 14,
	kObjectMoveCount = 15,
	kObjectState = 16,
	kObjectKeys = 17
};

enum ObjectFlag {
	kObjectActive = 0x01,	///< it can move
	kObjectVisible = 0x02,
	kObjectUseKeys = 0x04,
	kObjectHidden = 0x80
};

enum ObjectState {
	kStateHalfTile = 0x01,	///< between two tiles
	kStateHalfStep = 0x02,	///< the same for an object that stays on its tile
	kStateAnimated = 0x10	///< its picture changes, even when it doesn't move
};

enum {
	kDirectionUp = 0,
	kDirectionDown = 1,
	kDirectionLeft = 2,
	kDirectionRight = 3
};

/**
 * Time that the original needs to draw the view, in ms. It limits the speed of the characters on the computers
 * of the time. Measured on a video of the original.
 */
enum {
	kViewDuration = 60,
	kWholeViewDuration = 110	///< when all the tiles are copied to the screen
};

/** The offsets in the data of a sequence start before the data */
static const uint16 kSequenceHeaderSize = 0x28;
static const uint16 kSequenceBase = IcpScript::kSequenceStart - kSequenceHeaderSize;

} // End of namespace Xentar

#endif
