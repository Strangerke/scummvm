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

#include "common/debug.h"
#include "common/stream.h"

#include "xentar/anim.h"
#include "xentar/xentar.h"

namespace Xentar {

AnimPlayer::AnimPlayer(XentarEngine *engine) : _engine(engine), _animCount(0), _lastTick(0) {
	memset(_slots, 0, sizeof(_slots));
}

void AnimPlayer::load(Common::SeekableReadStream *stream) {
	free();
	if (!stream)
		return;

	_data.resize(stream->size());
	stream->read(_data.data(), _data.size());

	// Number of animations, their offsets, then the frames, and the scripts of the animations
	_animCount = readByte(0);
	for (uint i = 0; i < _animCount; ++i)
		setup(i, i);
}

// ICP host function 0x08
void AnimPlayer::free() {
	_data.clear();
}

// ICP host function 0x00
// Prepare an animation of the set, without starting it.
void AnimPlayer::setup(uint slot, uint anim) {
	if (_data.empty() || anim >= _animCount)
		return;

	Slot &s = getSlot(slot);
	memset(&s, 0, sizeof(s));
	s.start = s.pos = readWord(1 + anim * 2);
}

// ICP host function 0x01
void AnimPlayer::start(uint slot) {
	Slot &s = getSlot(slot);
	if (_data.empty() || !s.start)
		return;

	s.pos = s.start;
	s.state = kStateRunning;
}

// ICP host function 0x03
void AnimPlayer::stop(uint slot) {
	if (!_data.empty())
		getSlot(slot).state = kStateStopped;
}

// ICP host function 0x05. The original leaves the first slot and the last two
void AnimPlayer::stopAll() {
	if (_data.empty())
		return;

	for (uint i = 1; i < 8; ++i)
		_slots[i].state = kStateStopped;
}

// ICP host function 0x02
// Play a slot until its end.
void AnimPlayer::playWait(uint slot) {
	if (_data.empty())
		return;

	Slot &s = getSlot(slot);
	s.state = kStateOnce;
	while (_engine->isAnimEnabled() && s.state != kStateStopped && !_engine->shouldQuit())
		update();
}

// Only used by the demo. The slot goes on until its end
void AnimPlayer::finish(uint slot) {
	if (!_data.empty())
		getSlot(slot).state = kStateOnce;
}

void AnimPlayer::finishAll() {
	for (uint i = 1; i < 8; ++i) {
		if (_slots[i].state != kStateStopped)
			_slots[i].state = kStateOnce;
	}
}

// ICP host function 0x04. Same slots as stopAll()
void AnimPlayer::playAllWait() {
	if (_data.empty())
		return;

	finishAll();

	bool running = _engine->isAnimEnabled();
	while (running && !_engine->shouldQuit()) {
		update();

		running = false;
		for (uint i = 1; i < 8; ++i) {
			if (_slots[i].state != kStateStopped)
				running = true;
		}
	}
}

// ICP host function 0x06. The other slots don't move
void AnimPlayer::playBlocking(uint slot) {
	Slot &s = getSlot(slot);
	if (_data.empty() || !s.start)
		return;

	start(slot);
	while (s.state != kStateStopped && !_engine->shouldQuit()) {
		_engine->gameIdle();
		if (isFrameDue())
			updateSlot(s);
	}
}

// ICP host function 0x07
// Advance all the animations when the next frame is due.
void AnimPlayer::update() {
	if (_data.empty())
		return;

	_engine->gameIdle();

	if (!_engine->isAnimEnabled() || _engine->isAnimPaused() || !isFrameDue())
		return;

	for (uint i = 0; i < kSlotCount; ++i)
		updateSlot(_slots[i]);
}

bool AnimPlayer::isFrameDue() {
	const uint16 ticks = _engine->getTicks();
	if ((uint16)(ticks - _lastTick) < _engine->getAnimInterval())
		return false;

	_lastTick = ticks;
	return true;
}

void AnimPlayer::updateSlot(Slot &slot) {
	if (slot.state == kStateStopped)
		return;

	if (slot.delay)
		--slot.delay;
	else
		runScript(slot);
}

// Run the script of an animation until the end of the frame
void AnimPlayer::runScript(Slot &slot) {
	while (true) {
		const byte opcode = readByte(slot.pos++);

		if (opcode >= kOpFirstFrame && opcode != kOpEnd) {
			drawFrame(slot, opcode - kOpFirstFrame);
			continue;
		}

		switch (opcode) {
		case kOpEndOnce:
			if (slot.state == kStateOnce)
				slot.state = kStateStopped;
			break;
		case kOpWait:
			slot.delay = readByte(slot.pos++);
			break;
		case kOpRestart:
			slot.pos = slot.start;
			break;
		case kOpRepeatStart:
		case kOpRepeatStart2: {
			const uint loop = (opcode == kOpRepeatStart) ? 0 : 1;
			slot.repeatCount[loop] = readByte(slot.pos++);
			slot.repeatPos[loop] = slot.pos;
			break;
		}
		case kOpRepeatEnd:
		case kOpRepeatEnd2: {
			const uint loop = (opcode == kOpRepeatEnd) ? 0 : 1;
			if (--slot.repeatCount[loop])
				slot.pos = slot.repeatPos[loop];
			break;
		}
		default:
			slot.state = kStateStopped;
			break;
		}

		return;
	}
}

void AnimPlayer::drawFrame(Slot &slot, uint frame) {
	const uint pos = 1 + _animCount * 2 + frame * kFrameSize;
	const byte type = readByte(pos);

	switch (type >> 4) {
	case 1: {
		// Copy an area. The horizontal values are in groups of 8 pixels
		const uint x1 = readByte(pos + 1);
		const uint y1 = readWord(pos + 2);
		const uint x2 = readByte(pos + 4);
		const uint y2 = readWord(pos + 5);
		const Common::Rect src(x1 * 8, y1, (x2 + 1) * 8, y2 + 1);
		const Common::Point dst(readByte(pos + 7) * 8, readWord(pos + 8));

		_engine->copyArea((type & 4) ? kPageHidden : kPageVram, dst, (type & 2) ? kPageHidden : kPageVram, src);
		break;
	}
	case 4:
		_engine->setColor(type & 15, readWord(pos + 1));
		break;
	default:
		// TODO: The other kinds of copy. No animation of KXASQ.VOL uses them
		debug(1, "TODO: animation frame of type %02X", type);
		slot.state = kStateStopped;
		break;
	}
}

} // End of namespace Xentar
