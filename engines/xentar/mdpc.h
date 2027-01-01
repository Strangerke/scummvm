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

#ifndef XENTAR_MDPC_H
#define XENTAR_MDPC_H

#include "common/array.h"
#include "common/mutex.h"

namespace Common {
class SeekableReadStream;
}

namespace OPL {
class OPL;
}

namespace Xentar {

/** Driver of the music, for an OPL2. The original calls it MDPC. */
class MdpcDriver {
public:
	MdpcDriver();
	~MdpcDriver();

	bool init();
	void loadVoices(Common::SeekableReadStream &stream);
	bool loadSong(Common::SeekableReadStream &stream);

	void play(uint16 mask, uint16 speed);
	void stop(uint16 mask, uint16 speed);
	void stopAll();
	void masterFade(byte volume, uint16 speed);
	bool isPlaying();

private:
	enum {
		kChannelCount = 9,
		kSongSize = 0x3000,
		kVoiceSize = 32,
		kProgramCount = 128,
		kNoVoice = 0xFF
	};

	enum LfoState {
		kLfoStart = 0,
		kLfoDelay = 1,
		kLfoRunning = 2
	};

	/** Low frequency oscillator: vibrato and tremolo */
	struct Lfo {
		// From the voice
		byte waveform;
		byte delay;
		uint16 rate;
		int8 pitchDepth;
		int8 volumeDepth;
		byte pitchShift;
		byte volumeShifts[2];

		bool hasVibrato;
		bool hasTremolo;
		uint16 speed;
		int16 pitchScale;
		byte state;
		uint16 counter;
		int16 value;
		int16 step;
	};

	struct Channel {
		uint16 mask;
		byte index;
		byte modulator;
		byte gate;
		byte volume;
		byte velocity;
		byte level;			// from the volume and the velocity
		byte voiceLevels[2];	// 0 is the loudest
		byte levels[2];		// 0 is silent
		byte pan;			// kPanCenter, or kPanOfVoice and above
		byte voicePan;
		uint16 defaultLength;
		uint16 pos;			// in the song
		uint16 loopPos;
		uint16 keyCounter;
		uint16 restCounter;
		uint16 lateness;
		uint32 pitch;
		uint16 frequency;
		bool isKeyOn;
		bool isSustained;
		byte note;			// 0 when there is none
		int8 transpose;
		byte program;
		int8 detune;
		bool isAdditive;
		byte commandCount;
		byte fade;			// FadeMode
		byte fadeLevel;
		uint16 fadeSpeed;
		uint16 fadeCounter;
		Lfo lfo;
	};

	enum FadeMode {
		kFadeNone = 0,
		kFadeIn = 1,
		kFadeOut = 0xFF
	};

	typedef void (MdpcDriver::*Command)(Channel &channel);
	static const Command kCommands[];

	bool checkEmHeader();
	void clearVoices();
	void indexVoices();

	void timerTick();
	void update();
	void channelTick(Channel &channel);
	bool commandLimit(Channel &channel);
	void channelFadeTick(Channel &channel);
	bool channelFadeStart(Channel &channel, byte fade, uint16 speed);
	void channelStop(Channel &channel);
	void resetChannels(uint16 mask);
	void computeTempo();
	void applyMute(uint16 mask);
	void updateVolume(Channel &channel);
	bool isChannelPlaying(const Channel &channel) const { return (_playingMask & channel.mask) != 0; }
	byte readByte(Channel &channel);
	uint16 readWord(Channel &channel);
	void skipBytes(Channel &channel, uint count);

	void cmdGate(Channel &channel, byte gate);
	void cmdVelocity(Channel &channel, byte velocity);
	void cmdPan(Channel &channel);
	void cmdTempoOffset(Channel &channel);
	void cmdPortamento(Channel &channel);
	void cmdProgramReset(Channel &channel);
	void cmdDetune(Channel &channel);
	void cmdFadeIn(Channel &channel);
	void cmdFadeOut(Channel &channel);
	void cmdLfoOn(Channel &channel);
	void cmdLfoOff(Channel &channel);
	void cmdRest(Channel &channel);
	void cmdVelocityRaw(Channel &channel);
	void cmdCall(Channel &channel);
	void cmdReturn(Channel &channel);
	void cmdLoopStart(Channel &channel);
	void cmdLoopEnd(Channel &channel);
	void cmdJump(Channel &channel);
	void cmdWriteReg(Channel &channel);
	void cmdNop1(Channel &channel);
	void cmdSkip1(Channel &channel);
	void cmdTranspose(Channel &channel);
	void cmdSetLoopPoint(Channel &channel);
	void cmdLfo(Channel &channel);
	void cmdMode(Channel &channel);
	void cmdVolume(Channel &channel);
	void cmdTempo(Channel &channel);
	void cmdProgram(Channel &channel);
	void cmdLoop(Channel &channel);
	void cmdEnd(Channel &channel);

	void lfoStart(Channel &channel);
	void lfoTick(Channel &channel);
	bool lfoDelay(Lfo &lfo);
	void lfoRestart(Lfo &lfo);
	void lfoStop(Lfo &lfo);
	int16 lfoWave(Lfo &lfo);
	bool lfoAddStep(Lfo &lfo);
	bool lfoNextPeriod(Lfo &lfo);
	uint16 lfoRand();
	void lfoApplyPitch(Channel &channel, int16 wave);
	void lfoApplyVolume(Channel &channel, int16 wave);
	void lfoApplyVolumeOp(Channel &channel, uint op, int16 &wave);
	uint16 freqToBlockFnum(uint32 pitch) const;

	void reloadPrograms();
	void setProgramIfChanged(Channel &channel, byte program);
	void setProgram(Channel &channel, byte program);
	byte keyOffSave(const Channel &channel);
	void keyOnRestore(const Channel &channel, byte key);
	void writeVoice(Channel &channel, const byte *voice);
	void writeOpPair(const Channel &channel, byte reg, const byte *values, byte mask);

	void writeLevels(Channel &channel);
	void writeLevel(Channel &channel, uint op);
	void writeOpLevel(Channel &channel, uint op, byte level);
	byte scaleByFade(const Channel &channel, byte level) const;

	void noteOn(Channel &channel);
	uint16 noteToFreq(const Channel &channel, uint32 &pitch) const;
	void writeFreq(Channel &channel, uint16 frequency);
	void noteOff(Channel &channel);
	void keyOff(const Channel &channel);
	void silenceOps(const Channel &channel);

	void resetChip();
	void resetShadow();
	void rewriteChip();
	void rewriteOpPair(byte reg);
	void rewriteReg(byte reg);
	void writeLevelReg(byte reg, byte value);
	void writeReg(byte reg, byte value);

	Common::Mutex _mutex;	// the timer has its own thread
	OPL::OPL *_opl;
	byte _registers[256];	// last values written to the chip
	byte _song[kSongSize];
	uint _trackCount;
	uint16 _playingMask;
	byte _fadeMode;
	uint _baseTempo;
	uint _tempoOffset;
	uint _ticksPerStep;
	Channel _channels[kChannelCount];
	Common::Array<byte> _voices;
	byte _programs[kProgramCount];	// voice of each program
	byte _masterVolume;
	uint16 _randSeed;
};

} // End of namespace Xentar

#endif
