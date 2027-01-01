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

#include "audio/fmopl.h"
#include "common/stream.h"

#include "xentar/mdpc.h"

namespace Xentar {

enum {
	kRegTest = 0x01,
	kRegCsm = 0x08,
	kRegOperator = 0x20,	// first of the 4 groups that a voice sets
	kRegLevel = 0x40,
	kRegFrequency = 0xA0,
	kRegKeyOn = 0xB0,
	kRegRhythm = 0xBD,
	kRegFeedback = 0xC0,
	kRegWaveform = 0xE0,

	kWaveformSelect = 0x20,	// in kRegTest
	kLevelMask = 0x3F,		// in kRegLevel, 0x3F is silent
	kKeyOn = 0x20,			// in kRegKeyOn

	kCarrier = 3,
	kVoiceProgram = 0x10	// in a voice
};

static const byte kModulators[] = { 0x00, 0x01, 0x02, 0x08, 0x09, 0x0A, 0x10, 0x11, 0x12 };

MdpcDriver::MdpcDriver() : _opl(nullptr), _registers(), _trackCount(6), _channels() {
	clearVoices();
}

MdpcDriver::~MdpcDriver() {
	delete _opl;
}

// The original also has ten voices of its own, but the ones of the game replace them
bool MdpcDriver::init() {
	_opl = OPL::Config::create();
	if (!_opl || !_opl->init())
		return false;

	for (uint i = 0; i < kChannelCount; ++i) {
		_channels[i].mask = 1 << i;
		_channels[i].index = i;
		_channels[i].modulator = kModulators[i];
		_channels[i].volume = 0x40;
	}

	resetChip();
	clearVoices();

	for (uint i = 0; i < kChannelCount; ++i) {
		noteOff(_channels[i]);
		silenceOps(_channels[i]);
	}

	return true;
}

void MdpcDriver::loadVoices(Common::SeekableReadStream &stream) {
	clearVoices();

	_voices.resize(stream.size() / kVoiceSize * kVoiceSize);
	_voices.resize(stream.read(_voices.data(), _voices.size()) / kVoiceSize * kVoiceSize);
	indexVoices();
}

void MdpcDriver::clearVoices() {
	_voices.clear();
	memset(_programs, kNoVoice, sizeof(_programs));
}

void MdpcDriver::indexVoices() {
	for (uint i = 0; i < _voices.size() / kVoiceSize; ++i)
		_programs[_voices[i * kVoiceSize + kVoiceProgram] % kProgramCount] = i;
}

void MdpcDriver::noteOff(Channel &channel) {
	channel.note = 0;
	channel.isKeyOn = false;
	keyOff(channel);
}

void MdpcDriver::keyOff(const Channel &channel) {
	const byte reg = kRegKeyOn + channel.index;
	writeReg(reg, _registers[reg] & ~kKeyOn);
}

void MdpcDriver::silenceOps(const Channel &channel) {
	writeLevelReg(kRegLevel + kCarrier + channel.modulator, kLevelMask);
	writeLevelReg(kRegLevel + channel.modulator, kLevelMask);
}

void MdpcDriver::resetChip() {
	for (uint reg = 0; reg < 4; ++reg)
		writeReg(reg, 0);
	writeReg(kRegCsm, 0);

	resetShadow();
	writeReg(kRegTest, kWaveformSelect);
}

// Forget the values of the registers, and silence the chip
void MdpcDriver::resetShadow() {
	memset(_registers, 0, sizeof(_registers));
	memset(_registers + kRegLevel, kLevelMask, 0x20);
	rewriteChip();
}

// Write the values of all the registers again
void MdpcDriver::rewriteChip() {
	for (uint i = 0; i < _trackCount; ++i) {
		const Channel &channel = _channels[i];
		const byte reg = kRegKeyOn + channel.index;
		writeReg(reg, _registers[reg] & ~kKeyOn);

		for (uint group = 0; group < 4; ++group)
			rewriteOpPair(kRegOperator * (group + 1) + channel.modulator);
		rewriteOpPair(kRegWaveform + channel.modulator);

		rewriteReg(kRegFeedback + channel.index);
		rewriteReg(kRegFrequency + channel.index);
		rewriteReg(reg);
	}

	rewriteReg(kRegRhythm);
}

void MdpcDriver::rewriteOpPair(byte reg) {
	rewriteReg(reg);
	rewriteReg(reg + kCarrier);
}

void MdpcDriver::rewriteReg(byte reg) {
	writeReg(reg, _registers[reg]);
}

// Change the level of an operator, and keep the other bits
void MdpcDriver::writeLevelReg(byte reg, byte value) {
	writeReg(reg, (_registers[reg] & ~kLevelMask) | value);
}

void MdpcDriver::writeReg(byte reg, byte value) {
	_registers[reg] = value;
	_opl->writeReg(reg, value);
}

} // End of namespace Xentar
