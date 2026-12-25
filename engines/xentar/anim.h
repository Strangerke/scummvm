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

#ifndef XENTAR_ANIM_H
#define XENTAR_ANIM_H

#include "common/array.h"

namespace Common {
class SeekableReadStream;
}

namespace Xentar {

class XentarEngine;

/**
 * Plays the animations of a picture.
 *
 * An animation is a small script, that copies parts of a second picture, drawn on
 * the hidden page, to the screen. Up to ten of them are played at the same time.
 */
class AnimPlayer {
public:
	AnimPlayer(XentarEngine *engine);

	/** Load a set of animations, and prepare all of them. The stream can be nullptr when there is none. */
	void load(Common::SeekableReadStream *stream);
	void free();

	/** Prepare an animation of the set, without starting it. */
	void setup(uint slot, uint anim);
	void start(uint slot);
	void stop(uint slot);
	void stopAll();

	/** Play a slot until its end. */
	void playWait(uint slot);
	void playAllWait();
	void playBlocking(uint slot);

	/** Advance all the animations when the next frame is due. */
	void update();

private:
	enum {
		kSlotCount = 10,
		kFrameSize = 10
	};

	enum State {
		kStateStopped = 0,
		kStateOnce = 1,			///< stops at the next kOpEndOnce
		kStateRunning = 0xFF
	};

	struct Slot {
		byte state;
		byte delay;				///< frames to wait
		uint16 start;
		uint16 pos;
		uint16 repeatPos[2];	///< two nested loops
		byte repeatCount[2];
	};

	Slot &getSlot(uint slot) { return _slots[slot < kSlotCount ? slot : 0]; }
	byte readByte(uint pos) const { return pos < _data.size() ? _data[pos] : (byte)kOpEnd; }
	uint16 readWord(uint pos) const { return readByte(pos) | (readByte(pos + 1) << 8); }

	bool isFrameDue();
	void updateSlot(Slot &slot);
	void runScript(Slot &slot);
	void drawFrame(Slot &slot, uint frame);

	enum Opcode {
		kOpStop = 0,
		kOpEndOnce = 1,
		kOpWait = 2,
		kOpRestart = 3,
		kOpStop2 = 4,
		kOpRepeatStart = 5,		///< followed by the number of times
		kOpRepeatEnd = 6,
		kOpRepeatStart2 = 7,
		kOpRepeatEnd2 = 8,
		kOpFirstFrame = 0x14,	///< from this one, draw a frame
		kOpEnd = 0xFF
	};

	XentarEngine *_engine;
	Common::Array<byte> _data;
	uint _animCount;
	Slot _slots[kSlotCount];
	uint16 _lastTick;
};

} // End of namespace Xentar

#endif
