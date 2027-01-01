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
#include "common/endian.h"
#include "common/func.h"
#include "common/stream.h"
#include "common/textconsole.h"

#include "xentar/mdpc.h"

namespace Xentar {

enum {
	kRegTest = 0x01,
	kRegCsm = 0x08,
	kRegOperator = 0x20,
	kRegLevel = 0x40,
	kRegFrequency = 0xA0,
	kRegKeyOn = 0xB0,
	kRegRhythm = 0xBD,
	kRegFeedback = 0xC0,
	kRegWaveform = 0xE0,

	kWaveformSelect = 0x20,
	kLevelMask = 0x3F,
	kKeyOn = 0x20,

	kCarrier = 3,

	// In a voice
	kVoiceWaveforms = 8,
	kVoiceFeedback = 0x0A,
	kVoiceLfoWaveform = 0x0C,
	kVoiceLfoDelay = 0x0D,
	kVoiceLfoRate = 0x0E,
	kVoiceProgram = 0x10,
	kVoicePan = 0x11,
	kVoicePitchDepth = 0x12,
	kVoiceVolumeDepth = 0x13,
	kVoicePitchShift = 0x14,

	kPanCenter = 0x40,
	kPanOfVoice = 0x80,
	kFadeMax = 0x80,
	kNoteCount = 0x60,

	kTimerRate = 128,
	kTicksPerLength = 20,	// a quarter note has a length of 48
	kMaxCommands = 0x40,

	// Masks of the tracks
	kAllTracks = 0xFFFF,
	kWithoutFade = 0x4000,
	kWithLoop = 0x8000
};

static const byte kModulators[] = { 0x00, 0x01, 0x02, 0x08, 0x09, 0x0A, 0x10, 0x11, 0x12 };
static const uint16 kFNumbers[] = { 343, 363, 385, 408, 432, 458, 485, 514, 544, 577, 611, 647 };
static const uint16 kLengths[] = {
	3, 6, 12, 24, 48, 96, 192, 9, 18, 36, 72, 144, 2, 4, 8, 16, 32, 64, 42, 84, 168, 30, 60, 120, 384, 288, 240, 336
};

// Piano, for the programs from 0x80
static const byte kDefaultVoice[] = {
	0x21, 0x11, 0x4C, 0x00, 0xF1, 0xF2, 0x63, 0x72, 0x00, 0x00, 0x04, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x41, 0x2E, 0x50, 0x69, 0x61, 0x6E, 0x6F, 0x20
};

static int lfoGetScale(byte shift) {
	return MIN(1 << (shift & 0x0F), 0x7FFF);
}

const MdpcDriver::Command MdpcDriver::kCommands[] = {
	/* 0xE4 */ &MdpcDriver::cmdPan, &MdpcDriver::cmdTempoOffset, &MdpcDriver::cmdPortamento, &MdpcDriver::cmdProgramReset,
	/* 0xE8 */ &MdpcDriver::cmdDetune, &MdpcDriver::cmdFadeIn, &MdpcDriver::cmdFadeOut, &MdpcDriver::cmdLfoOn,
	/* 0xEC */ &MdpcDriver::cmdLfoOff, &MdpcDriver::cmdRest, &MdpcDriver::cmdVelocityRaw, &MdpcDriver::cmdCall,
	/* 0xF0 */ &MdpcDriver::cmdReturn, &MdpcDriver::cmdLoopStart, &MdpcDriver::cmdLoopEnd, &MdpcDriver::cmdJump,
	/* 0xF4 */ &MdpcDriver::cmdWriteReg, &MdpcDriver::cmdNop1, &MdpcDriver::cmdSkip1, &MdpcDriver::cmdTranspose,
	/* 0xF8 */ &MdpcDriver::cmdSetLoopPoint, &MdpcDriver::cmdLfo, &MdpcDriver::cmdMode, &MdpcDriver::cmdVolume,
	/* 0xFC */ &MdpcDriver::cmdTempo, &MdpcDriver::cmdProgram, &MdpcDriver::cmdLoop, &MdpcDriver::cmdEnd
};

MdpcDriver::MdpcDriver() : _opl(nullptr), _registers(), _song(), _trackCount(6), _playingMask(0), _fadeMode(kFadeNone),
	_baseTempo(0), _tempoOffset(0), _ticksPerStep(0), _channels(), _masterVolume(0x3C), _randSeed(0) {
	clearVoices();
}

MdpcDriver::~MdpcDriver() {
	if (_opl)
		_opl->stop();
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
		_channels[i].fadeLevel = kFadeMax;
	}

	resetChip();
	clearVoices();

	for (uint i = 0; i < kChannelCount; ++i) {
		noteOff(_channels[i]);
		silenceOps(_channels[i]);
	}

	_opl->start(new Common::Functor0Mem<void, MdpcDriver>(this, &MdpcDriver::timerTick), kTimerRate);
	return true;
}

void MdpcDriver::loadVoices(Common::SeekableReadStream &stream) {
	Common::StackLock lock(_mutex);
	clearVoices();

	_voices.resize(stream.size() / kVoiceSize * kVoiceSize);
	_voices.resize(stream.read(_voices.data(), _voices.size()) / kVoiceSize * kVoiceSize);
	indexVoices();
}

bool MdpcDriver::loadSong(Common::SeekableReadStream &stream) {
	Common::StackLock lock(_mutex);
	stopAll();

	if (stream.size() > kSongSize)
		return false;
	stream.read(_song, stream.size());
	return checkEmHeader();
}

bool MdpcDriver::checkEmHeader() {
	byte sum = 0;
	for (uint i = 0; i < 16; ++i)
		sum += _song[i];
	if (READ_BE_UINT16(_song) != MKTAG16('E', 'M') || sum)
		return false;

	_trackCount = MIN<uint>(_song[3], kChannelCount);
	return true;
}

/**
 * Start the song.
 *
 * @param mask	tracks to play, kWithoutFade and kWithLoop
 * @param speed	of the fade in
 */
void MdpcDriver::play(uint16 mask, uint16 speed) {
	Common::StackLock lock(_mutex);
	if (!checkEmHeader())
		return;

	stopAll();
	resetShadow();
	_fadeMode = (mask & kWithoutFade) ? kFadeNone : kFadeIn;
	resetChannels(kAllTracks);

	for (uint i = 0; i < _trackCount; ++i) {
		const uint16 pos = READ_LE_UINT16(_song + 16 + i * 2);
		if (!pos)
			continue;

		Channel &channel = _channels[i];
		channel.pos = pos;
		channel.loopPos = pos;
		_playingMask |= channel.mask;
		channel.fade = kFadeNone;
		channelFadeStart(channel, _fadeMode, speed);
	}

	_baseTempo = 120;
	_tempoOffset = 0;
	computeTempo();
	applyMute(mask);
}

// The original can mute some tracks, and play a song without its loop
void MdpcDriver::applyMute(uint16 mask) {
	const uint16 tracks = (1 << _trackCount) - 1;
	if (~mask & (tracks | kWithLoop))
		warning("MdpcDriver::applyMute - STUB - Not used, please report it otherwise");
}

/**
 * Stop the song.
 *
 * @param mask	tracks to stop, and kWithoutFade
 * @param speed	of the fade out
 */
void MdpcDriver::stop(uint16 mask, uint16 speed) {
	Common::StackLock lock(_mutex);
	if (!_playingMask)
		return;

	_fadeMode = (mask & kWithoutFade) ? kFadeNone : kFadeOut;
	for (uint i = 0; i < _trackCount; ++i) {
		if ((mask & (1 << i)) && !channelFadeStart(_channels[i], _fadeMode, speed))
			channelStop(_channels[i]);
	}
}

void MdpcDriver::stopAll() {
	stop(kAllTracks, 0);
}

// Change the master volume, at once when the speed is 0
void MdpcDriver::masterFade(byte volume, uint16 speed) {
	Common::StackLock lock(_mutex);
	if (speed)
		warning("MdpcDriver::masterFade - STUB - Not used, please report it otherwise");

	if (volume == _masterVolume)
		return;

	_masterVolume = volume;
	reloadPrograms();
}

bool MdpcDriver::isPlaying() {
	Common::StackLock lock(_mutex);
	return _playingMask != 0;
}

void MdpcDriver::clearVoices() {
	_voices.clear();
	memset(_programs, kNoVoice, sizeof(_programs));
}

void MdpcDriver::indexVoices() {
	for (uint i = 0; i < _voices.size() / kVoiceSize; ++i)
		_programs[_voices[i * kVoiceSize + kVoiceProgram] % kProgramCount] = i;
}

void MdpcDriver::timerTick() {
	Common::StackLock lock(_mutex);
	if (_playingMask)
		update();
}

void MdpcDriver::update() {
	for (uint i = 0; i < _trackCount; ++i) {
		if (!isChannelPlaying(_channels[i]))
			continue;

		channelTick(_channels[i]);
		channelFadeTick(_channels[i]);
		lfoTick(_channels[i]);
	}
}

// Read the track until the next note, when the last one is over
void MdpcDriver::channelTick(Channel &channel) {
	uint16 ticks = _ticksPerStep;
	if (channel.note) {
		if (channel.keyCounter > ticks) {
			channel.keyCounter -= ticks;
			return;
		}

		if (channel.restCounter || !channel.isSustained)
			noteOff(channel);
		ticks -= channel.keyCounter;
		channel.keyCounter = 0;
	}

	if (channel.restCounter > ticks) {
		channel.restCounter -= ticks;
		return;
	}
	channel.lateness = ticks - channel.restCounter;
	channel.restCounter = 0;

	uint16 duration;
	while (true) {
		byte value = readByte(channel);
		if (value >= 0xA0) {
			if (value != 0xED && commandLimit(channel))
				return;

			if (value >= 0xE4)
				(this->*kCommands[value - 0xE4])(channel);
			else if (value >= 0xD0)
				cmdVelocity(channel, value - 0xD0);
			else if (value >= 0xC8)
				cmdGate(channel, value - 0xC8);

			if (!isChannelPlaying(channel))
				return;
			continue;
		}

		channel.commandCount = 0;
		uint16 length = channel.defaultLength;
		if (value >= 0x9C) {
			const bool isDefault = value == 0x9C;
			length = 0;
			do {
				value = readByte(channel);
				length += value;
			} while (value == 0xFF);
			if (isDefault)
				channel.defaultLength = length;
			value = readByte(channel);
		} else if (value >= 0x80) {
			length = kLengths[value - 0x80];
			channel.defaultLength = length;
			value = readByte(channel);
		}

		if (value) {
			value += channel.transpose;
			if (value > kNoteCount)
				value = channel.transpose < 0 ? 1 : kNoteCount;
		}
		channel.note = value;

		duration = length * kTicksPerLength;
		if (duration > channel.lateness)
			break;
		channel.lateness -= duration;
	}

	duration -= channel.lateness;
	channel.lateness = 0;

	if (channel.note) {
		noteOn(channel);
		channel.restCounter = duration * (7 - channel.gate) / 8;
		channel.keyCounter = duration - channel.restCounter;
	} else {
		channel.restCounter = duration;
		channel.keyCounter = 0;
	}

	if (!channel.keyCounter && channel.isKeyOn)
		noteOff(channel);
}

// Stop a track that has no note any more
bool MdpcDriver::commandLimit(Channel &channel) {
	if (++channel.commandCount < kMaxCommands)
		return false;

	cmdEnd(channel);
	return true;
}

void MdpcDriver::channelFadeTick(Channel &channel) {
	if (channel.fade == kFadeNone) {
		if (_fadeMode == kFadeOut)
			channelStop(channel);
		return;
	}

	const uint counter = channel.fadeCounter + channel.fadeSpeed;
	const int step = counter >> 14;
	channel.fadeCounter = counter & 0x3FFF;
	if (!step)
		return;

	const int level = channel.fadeLevel + (channel.fade == kFadeOut ? -step : step);
	if (level < 0 || level >= kFadeMax)
		channel.fade = kFadeNone;
	channel.fadeLevel = CLIP<int>(level, 0, kFadeMax);
	writeLevels(channel);
}

bool MdpcDriver::channelFadeStart(Channel &channel, byte fade, uint16 speed) {
	if (fade == kFadeNone)
		return false;

	channel.fadeSpeed = speed;
	if (channel.fade == kFadeNone)
		channel.fadeLevel = fade == kFadeIn ? 0 : kFadeMax;
	channel.fade = fade;
	writeLevels(channel);
	return true;
}

void MdpcDriver::channelStop(Channel &channel) {
	_playingMask &= ~channel.mask;
	silenceOps(channel);
	noteOff(channel);
}

void MdpcDriver::resetChannels(uint16 mask) {
	for (uint i = 0; i < kChannelCount; ++i) {
		if (!(mask & (1 << i)))
			continue;

		Channel &channel = _channels[i];
		channelStop(channel);

		channel.gate = 7;
		channel.volume = 0x40;
		channel.velocity = 0x6E;
		channel.level = 0x6E;
		channel.pan = 0xC0;
		channel.defaultLength = 48;
		channel.pos = 0;
		channel.loopPos = 0;
		channel.keyCounter = 0;
		channel.restCounter = 0;
		channel.lateness = 0;
		channel.pitch = 0;
		channel.frequency = 0;
		channel.isSustained = false;
		channel.transpose = 0;
		channel.program = 0xFF;
		channel.detune = 0;
		channel.isAdditive = false;
		channel.commandCount = 0;
		channel.fade = kFadeNone;
		channel.fadeLevel = kFadeMax;
		channel.fadeSpeed = 0;
		channel.fadeCounter = 0;
		channel.lfo = Lfo();
	}
}

void MdpcDriver::computeTempo() {
	_ticksPerStep = CLIP<uint>(_baseTempo + _tempoOffset, 32, 1000) / 8;
}

void MdpcDriver::updateVolume(Channel &channel) {
	channel.level = MIN(channel.velocity * channel.volume >> 6, 0x7F);
	writeLevels(channel);
}

byte MdpcDriver::readByte(Channel &channel) {
	return channel.pos < kSongSize ? _song[channel.pos++] : 0xFF;
}

uint16 MdpcDriver::readWord(Channel &channel) {
	const byte low = readByte(channel);
	return low | (readByte(channel) << 8);
}

void MdpcDriver::skipBytes(Channel &channel, uint count) {
	while (count--)
		readByte(channel);
}

void MdpcDriver::cmdGate(Channel &channel, byte gate) {
	channel.gate = gate;
}

void MdpcDriver::cmdVelocity(Channel &channel, byte velocity) {
	channel.velocity = velocity * 8;
	updateVolume(channel);
}

void MdpcDriver::cmdPan(Channel &channel) {
	const byte pan = readByte(channel);
	channel.pan = pan ? MIN<byte>(pan, kPanOfVoice) : kPanCenter;
	updateVolume(channel);
}

void MdpcDriver::cmdProgramReset(Channel &channel) {
	readByte(channel);
	setProgramIfChanged(channel, 0);
}

void MdpcDriver::cmdDetune(Channel &channel) {
	channel.detune = readByte(channel);
}

void MdpcDriver::cmdFadeOut(Channel &channel) {
	const uint16 speed = readWord(channel);
	if (_fadeMode != kFadeNone)
		return;

	if (speed < 2)
		channel.fade = speed ? kFadeOut : kFadeNone;
	else
		channelFadeStart(channel, kFadeOut, speed);
}

void MdpcDriver::cmdTranspose(Channel &channel) {
	channel.transpose = readByte(channel);
}

void MdpcDriver::cmdSetLoopPoint(Channel &channel) {
	channel.loopPos = channel.pos;
}

void MdpcDriver::cmdMode(Channel &channel) {
	const byte mode = readByte(channel);
	if (mode == 4 || mode == 5) {
		channel.isSustained = mode == 5;
		return;
	}

	warning("MdpcDriver::cmdMode %d - STUB - Not used, please report it otherwise", mode);
	// The others are markers, with a name
	if (mode >= 6) {
		while (channel.pos < kSongSize && readByte(channel))
			;
	}
}

void MdpcDriver::cmdVolume(Channel &channel) {
	channel.volume = readByte(channel);
	updateVolume(channel);
}

void MdpcDriver::cmdTempo(Channel &channel) {
	_baseTempo = readByte(channel);
	computeTempo();
}

void MdpcDriver::cmdProgram(Channel &channel) {
	setProgramIfChanged(channel, readByte(channel));
}

void MdpcDriver::cmdLoop(Channel &channel) {
	channel.pos = channel.loopPos;
}

void MdpcDriver::cmdEnd(Channel &channel) {
	channelStop(channel);
}

void MdpcDriver::cmdTempoOffset(Channel &channel) {
	warning("MdpcDriver::cmdTempoOffset - STUB - Not used, please report it otherwise");
	skipBytes(channel, 1);
}

void MdpcDriver::cmdPortamento(Channel &channel) {
	warning("MdpcDriver::cmdPortamento - STUB - Not used, please report it otherwise");
	skipBytes(channel, 1);
}

void MdpcDriver::cmdFadeIn(Channel &channel) {
	warning("MdpcDriver::cmdFadeIn - STUB - Not used, please report it otherwise");
	skipBytes(channel, 2);
}

void MdpcDriver::cmdLfoOn(Channel &channel) {
	warning("MdpcDriver::cmdLfoOn - STUB - Not used, please report it otherwise");
}

void MdpcDriver::cmdLfoOff(Channel &channel) {
	warning("MdpcDriver::cmdLfoOff - STUB - Not used, please report it otherwise");
}

void MdpcDriver::cmdRest(Channel &channel) {
	warning("MdpcDriver::cmdRest - STUB - Not used, please report it otherwise");
	while (readByte(channel) == 0xFF && channel.pos < kSongSize)
		;
}

void MdpcDriver::cmdVelocityRaw(Channel &channel) {
	warning("MdpcDriver::cmdVelocityRaw - STUB - Not used, please report it otherwise");
	skipBytes(channel, 1);
}

void MdpcDriver::cmdCall(Channel &channel) {
	warning("MdpcDriver::cmdCall - STUB - Not used, please report it otherwise");
	skipBytes(channel, 2);
}

void MdpcDriver::cmdReturn(Channel &channel) {
	warning("MdpcDriver::cmdReturn - STUB - Not used, please report it otherwise");
}

void MdpcDriver::cmdLoopStart(Channel &channel) {
	warning("MdpcDriver::cmdLoopStart - STUB - Not used, please report it otherwise");
	skipBytes(channel, 1);
}

void MdpcDriver::cmdLoopEnd(Channel &channel) {
	warning("MdpcDriver::cmdLoopEnd - STUB - Not used, please report it otherwise");
}

void MdpcDriver::cmdJump(Channel &channel) {
	warning("MdpcDriver::cmdJump - STUB - Not used, please report it otherwise");
	skipBytes(channel, 2);
}

void MdpcDriver::cmdWriteReg(Channel &channel) {
	warning("MdpcDriver::cmdWriteReg - STUB - Not used, please report it otherwise");
	skipBytes(channel, 2);
}

void MdpcDriver::cmdNop1(Channel &channel) {
	warning("MdpcDriver::cmdNop1 - STUB - Not used, please report it otherwise");
	skipBytes(channel, 1);
}

void MdpcDriver::cmdSkip1(Channel &channel) {
	warning("MdpcDriver::cmdSkip1 - STUB - Not used, please report it otherwise");
	skipBytes(channel, 2);
}

void MdpcDriver::cmdLfo(Channel &channel) {
	warning("MdpcDriver::cmdLfo - STUB - Not used, please report it otherwise");
	skipBytes(channel, 7);
}

void MdpcDriver::lfoStart(Channel &channel) {
	Lfo &lfo = channel.lfo;
	lfo.hasVibrato = false;
	lfo.hasTremolo = false;
	lfo.state = kLfoStart;
	lfo.value = 0;
	lfo.counter = 0;
	lfo.step = 1;
	if (!lfo.rate)
		return;

	lfo.speed = MIN(lfo.rate + 1, 0xFFFF);
	lfo.hasTremolo = lfo.volumeDepth != 0;
	lfo.hasVibrato = lfo.pitchDepth != 0;
	lfo.pitchScale = CLIP<int>(lfo.pitchDepth * lfoGetScale(lfo.pitchShift), -0x7FFF, 0x7FFF);
}

void MdpcDriver::lfoTick(Channel &channel) {
	Lfo &lfo = channel.lfo;
	if (!lfo.hasVibrato && !lfo.hasTremolo)
		return;

	if (lfo.state == kLfoStart) {
		if (!lfoDelay(lfo))
			return;
	} else if (lfo.state == kLfoDelay) {
		if (--lfo.counter)
			return;
		lfoRestart(lfo);
	}

	if (lfo.step) {
		const int16 wave = lfoWave(lfo);
		if (lfo.hasVibrato)
			lfoApplyPitch(channel, wave);
		if (lfo.hasTremolo)
			lfoApplyVolume(channel, wave);
	}
	++lfo.counter;
}

// Return true when there is nothing to wait for
bool MdpcDriver::lfoDelay(Lfo &lfo) {
	if (lfo.delay > 1) {
		lfo.counter = lfo.delay - 1;
		lfo.state = kLfoDelay;
		return false;
	}

	if (lfo.delay)
		lfoRestart(lfo);
	lfo.state = kLfoRunning;
	return true;
}

void MdpcDriver::lfoRestart(Lfo &lfo) {
	const bool isFalling = lfo.waveform == 4;
	lfo.counter = 0;
	lfo.value = isFalling ? 0x7FFF : 0;
	lfo.step = isFalling ? -1 : 1;
	lfo.state = kLfoRunning;
}

void MdpcDriver::lfoStop(Lfo &lfo) {
	lfo.value = 0;
	lfo.step = 0;
}

int16 MdpcDriver::lfoWave(Lfo &lfo) {
	const int16 last = lfo.value;

	switch (lfo.waveform % 8) {
	case 0:	// Saw
		if (lfoAddStep(lfo)) {
			lfo.value = 0;
			return last;
		}
		break;
	case 1:	// Square
		if (lfoNextPeriod(lfo))
			lfo.value ^= 0x7FFF;
		break;
	case 3:	// Random
		if (lfoNextPeriod(lfo))
			lfo.value = lfoRand();
		break;
	case 4:	// Ramp, then the last value is held
	case 6:
		if (lfoAddStep(lfo))
			lfo.step = 0;
		break;
	case 5:	// Only one triangle
		if (lfoAddStep(lfo)) {
			lfo.step = -lfo.step;
			if (lfo.step > 0)
				lfoStop(lfo);
		}
		break;
	default:	// Triangle
		if (lfoAddStep(lfo))
			lfo.step = -lfo.step;
		break;
	}

	return lfo.value;
}

// Return true, without any change, when the sign of the value would be different
bool MdpcDriver::lfoAddStep(Lfo &lfo) {
	const int16 value = (int16)(uint16)(lfo.value + lfo.step * lfo.speed);
	if ((value ^ lfo.value) < 0)
		return true;

	lfo.value = value;
	return false;
}

bool MdpcDriver::lfoNextPeriod(Lfo &lfo) {
	if (!((lfo.counter * lfo.speed) & 0x8000))
		return false;

	lfo.counter = 0;
	return true;
}

uint16 MdpcDriver::lfoRand() {
	const byte low = _randSeed & 0xFF;
	const byte high = _randSeed >> 8;
	const byte sum = low * 4 + high;
	const uint16 value = (uint16)(((sum << 8) | low) << 2) + low;
	_randSeed = (byte)(value + 0x19) | ((byte)((value >> 8) + high + 0x36) << 8);
	return _randSeed;
}

void MdpcDriver::lfoApplyPitch(Channel &channel, int16 wave) {
	const int16 change = (wave * channel.lfo.pitchScale) >> 15;
	const int16 frequency = freqToBlockFnum(channel.pitch);
	writeFreq(channel, frequency + ((frequency * change) >> 15));
}

uint16 MdpcDriver::freqToBlockFnum(uint32 pitch) const {
	uint octave = 0;
	while (pitch >= 0x2AE) {
		pitch >>= 1;
		++octave;
	}

	return pitch | (octave << 10);
}

void MdpcDriver::lfoApplyVolume(Channel &channel, int16 wave) {
	if (channel.isAdditive)
		lfoApplyVolumeOp(channel, 0, wave);
	lfoApplyVolumeOp(channel, 1, wave);
}

// The wave loses its sign, so the second operator can go the other way
void MdpcDriver::lfoApplyVolumeOp(Channel &channel, uint op, int16 &wave) {
	const Lfo &lfo = channel.lfo;
	const bool isNegative = (wave ^ lfo.volumeDepth) < 0;
	const uint scale = MIN<uint>(ABS<int>(lfo.volumeDepth) * lfoGetScale(lfo.volumeShifts[op]), 0xFFFF);
	wave = ABS<int>(wave);

	const int change = MIN<uint>((scale * wave) >> 20, 0x7F) >> 1;
	writeOpLevel(channel, op, MAX(channel.levels[op] + (isNegative ? -change : change), 0));
}

// Write the voices and the levels of all the channels again
void MdpcDriver::reloadPrograms() {
	for (uint i = 0; i < _trackCount; ++i)
		setProgram(_channels[i], _channels[i].program);
}

void MdpcDriver::setProgramIfChanged(Channel &channel, byte program) {
	if (channel.program != program)
		setProgram(channel, program);
}

void MdpcDriver::setProgram(Channel &channel, byte program) {
	channel.program = program;
	const byte *voice = kDefaultVoice;
	if (program < kProgramCount) {
		if (_programs[program] == kNoVoice)
			return;
		voice = &_voices[_programs[program] * kVoiceSize];
	}

	// The note goes on with the new voice
	const byte key = keyOffSave(channel);
	writeVoice(channel, voice);
	writeLevels(channel);
	keyOnRestore(channel, key);
}

byte MdpcDriver::keyOffSave(const Channel &channel) {
	const byte key = _registers[kRegKeyOn + channel.index] & kKeyOn;
	keyOff(channel);
	return key;
}

void MdpcDriver::keyOnRestore(const Channel &channel, byte key) {
	const byte reg = kRegKeyOn + channel.index;
	writeReg(reg, (_registers[reg] & ~kKeyOn) | key);
}

void MdpcDriver::writeVoice(Channel &channel, const byte *voice) {
	keyOff(channel);

	for (uint op = 0; op < 2; ++op)
		channel.voiceLevels[op] = voice[2 + op] & kLevelMask;
	channel.voicePan = (int8)voice[kVoicePan] > 0 ? voice[kVoicePan] : kPanCenter;

	for (uint i = 0; i < 4; ++i)
		writeOpPair(channel, kRegOperator * (i + 1), voice + i * 2, 0xFF);
	writeOpPair(channel, kRegWaveform, voice + kVoiceWaveforms, 3);

	const byte feedback = voice[kVoiceFeedback] & 0x0F;
	writeReg(kRegFeedback + channel.index, feedback);
	channel.isAdditive = (feedback & 1) != 0;

	Lfo &lfo = channel.lfo;
	lfo.waveform = voice[kVoiceLfoWaveform];
	lfo.delay = voice[kVoiceLfoDelay];
	lfo.rate = READ_LE_UINT16(voice + kVoiceLfoRate);
	lfo.pitchDepth = voice[kVoicePitchDepth];
	lfo.volumeDepth = voice[kVoiceVolumeDepth];
	lfo.pitchShift = voice[kVoicePitchShift];
	// The original takes these two at a wrong place: they come from the song instead of the voice
	const byte *shifts = _song + 0x2A5 + channel.index * 0x82;
	lfo.volumeShifts[0] = shifts[0];
	lfo.volumeShifts[1] = shifts[1];
	lfoStart(channel);
}

void MdpcDriver::writeOpPair(const Channel &channel, byte reg, const byte *values, byte mask) {
	reg += channel.modulator;
	writeReg(reg, values[0] & mask);
	writeReg(reg + kCarrier, values[1] & mask);
}

void MdpcDriver::writeLevels(Channel &channel) {
	writeLevel(channel, 1);
	if (channel.isAdditive)
		writeLevel(channel, 0);
}

void MdpcDriver::writeLevel(Channel &channel, uint op) {
	channel.levels[op] = (kLevelMask - channel.voiceLevels[op]) * channel.level >> 7;
	writeOpLevel(channel, op, channel.levels[op]);
}

// In mono, the pan only makes the sound louder: the original takes the loudest side
void MdpcDriver::writeOpLevel(Channel &channel, uint op, byte level) {
	if (level) {
		const int pan = channel.pan < kPanOfVoice ? channel.pan : channel.voicePan;
		const int distance = ABS(pan - kPanCenter);
		level = MAX(MIN<int>(level + distance, kLevelMask), level - distance);
	}

	writeLevelReg(kRegLevel + channel.modulator + op * kCarrier, kLevelMask - scaleByFade(channel, level));
}

byte MdpcDriver::scaleByFade(const Channel &channel, byte level) const {
	if (channel.fadeLevel < kFadeMax)
		level = level * channel.fadeLevel >> 7;

	return MIN(level * _masterVolume >> 6, (int)kLevelMask);
}

void MdpcDriver::noteOn(Channel &channel) {
	const uint16 frequency = noteToFreq(channel, channel.pitch);
	writeFreq(channel, frequency | (kKeyOn << 8));
	channel.isKeyOn = true;
	channel.lfo.state = kLfoStart;
}

uint16 MdpcDriver::noteToFreq(const Channel &channel, uint32 &pitch) const {
	const uint note = MIN<uint>(channel.note, kNoteCount) - 1;
	const uint octave = note / ARRAYSIZE(kFNumbers);
	const uint16 fNumber = kFNumbers[note % ARRAYSIZE(kFNumbers)];

	pitch = (fNumber << octave) + channel.detune;
	return (uint16)(fNumber + channel.detune) | (octave << 10);
}

// The key stays on if it was on for the last frequency, even after noteOff()
void MdpcDriver::writeFreq(Channel &channel, uint16 frequency) {
	frequency |= channel.frequency & (kKeyOn << 8);
	channel.frequency = frequency;
	writeReg(kRegFrequency + channel.index, frequency & 0xFF);
	writeReg(kRegKeyOn + channel.index, frequency >> 8);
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
