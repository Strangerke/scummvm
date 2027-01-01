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

private:
	enum {
		kChannelCount = 9,
		kVoiceSize = 32,
		kProgramCount = 128,
		kNoVoice = 0xFF
	};

	struct Channel {
		uint16 mask;
		byte index;
		byte modulator;		// offset of its registers. The ones of the carrier are 3 further
		byte volume;
		byte level;			// from the volume and the velocity
		byte voiceLevels[2];	// of the modulator and of the carrier, 0 is the loudest
		byte levels[2];		// the same with the level of the channel, 0 is silent
		byte pan;			// kPanCenter, or kPanOfVoice and above
		byte voicePan;
		uint32 pitch;		// F-number of the note, in octave 0
		uint16 frequency;	// octave and F-number, with the key
		bool isKeyOn;
		byte note;			// 0 when there is none
		byte program;
		int8 detune;
		bool isAdditive;	// the modulator is heard too
		byte fadeLevel;		// up to kFadeMax
	};

	void clearVoices();
	void indexVoices();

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

	OPL::OPL *_opl;
	byte _registers[256];	// last values written to the chip
	uint _trackCount;		// of the song
	Channel _channels[kChannelCount];
	Common::Array<byte> _voices;
	byte _programs[kProgramCount];	// voice of each program
	byte _masterVolume;
};

} // End of namespace Xentar

#endif
