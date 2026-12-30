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


#include "audio/audiostream.h"
#include "audio/decoders/raw.h"
#include "audio/decoders/voc.h"
#include "audio/mixer.h"
#include "common/memstream.h"
#include "common/ptr.h"
#include "common/textconsole.h"

#include "xentar/xentar.h"

namespace Xentar {

enum {
	kFirstEffectOfBank1 = 0x4A
};

/** Blocks of a VOC file */
enum VocBlock {
	kVocEnd = 0,
	kVocSound = 1,
	kVocMoreSound = 2,
	kVocSilence = 3,
	kVocRepeat = 6,
	kVocRepeatEnd = 7
};

// Decode a whole VOC file. The decoder of ScummVM ignores the silences and the repeated parts, which some effects need.
static Audio::AudioStream *makeVocStream(Common::SeekableReadStream &file) {
	Common::MemoryWriteStreamDynamic samples(DisposeAfterUse::NO);
	int rate = 0;
	int64 repeatStart = 0;
	uint repeatCount = 0;

	file.seek(20);
	file.seek(file.readUint16LE());

	byte type;
	while ((type = file.readByte()) != kVocEnd) {
		uint32 size = file.readUint16LE();
		size |= file.readByte() << 16;
		const int64 next = file.pos() + size;
		// The last block of a voice is cut
		if (next > file.size())
			break;

		switch (type) {
		case kVocSound: {
			// All the sounds of a file have the same rate, and they aren't compressed
			const int soundRate = Audio::getSampleRateFromVOCRate(file.readByte());
			file.skip(1);
			// A silence before them can have a lower one
			if (rate) {
				for (uint i = samples.size() * soundRate / rate - samples.size(); i > 0; --i)
					samples.writeByte(0x80);
			}
			rate = soundRate;
			samples.writeStream(&file, size - 2);
			break;
		}
		case kVocMoreSound:
			samples.writeStream(&file, size);
			break;
		case kVocSilence: {
			const uint length = file.readUint16LE() + 1;
			const int silenceRate = Audio::getSampleRateFromVOCRate(file.readByte());
			// Without a sound before, the rate of the file isn't known yet
			if (!rate)
				rate = silenceRate;
			for (uint i = length * rate / silenceRate; i > 0; --i)
				samples.writeByte(0x80);
			break;
		}
		case kVocRepeat:
			repeatCount = file.readUint16LE();
			repeatStart = next;
			break;
		case kVocRepeatEnd:
			if (repeatCount) {
				--repeatCount;
				file.seek(repeatStart);
				continue;
			}
			break;
		default:
			warning("makeVocStream: Block %d is ignored", type);
			break;
		}

		file.seek(next);
	}

	if (!samples.size())
		return nullptr;

	return Audio::makeRawStream(samples.getData(), samples.size(), rate, Audio::FLAG_UNSIGNED);
}

// ICP host functions 0x15 and 0xEB
// Stop the sound effect or the voice.
void XentarEngine::soundStop() {
	if (!_isSoundStarted)
		return;

	_isSoundStarted = false;
	_mixer->stopHandle(_soundHandle);
	inputWaitRelease();
}

// ICP host function 0x16
bool XentarEngine::soundIsPlaying() {
	if (_isSoundStarted && !_mixer->isSoundHandleActive(_soundHandle))
		_isSoundStarted = false;

	return _isSoundStarted;
}

// ICP host function 0x17
// Wait for the end of the sound effect or of the voice.
void XentarEngine::soundWait() {
	while (soundIsPlaying() && !shouldQuit())
		gameIdle();
}

// ICP host function 0xEA
// Play a sound effect instead of the current one. 0 only stops it.
bool XentarEngine::soundPlayEffect(uint effect) {
	soundStop();
	if (!effect || !_icpScript.getCommonByte(kCommonEffectsEnabled))
		return false;

	uint volume = kVolEff0;
	if (effect >= kFirstEffectOfBank1) {
		volume = kVolEff1;
		effect -= kFirstEffectOfBank1;
	}

	Common::ScopedPtr<Common::SeekableReadStream> file(_volumes.load(volume, effect));
	Audio::AudioStream *stream = file ? makeVocStream(*file) : nullptr;
	if (stream) {
		_mixer->playStream(Audio::Mixer::kSFXSoundType, &_soundHandle, stream);
		_isSoundStarted = true;
	}

	return true;
}

} // End of namespace Xentar
