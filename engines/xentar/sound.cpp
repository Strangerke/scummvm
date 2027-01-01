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
#include "common/config-manager.h"
#include "common/memstream.h"
#include "common/ptr.h"
#include "common/textconsole.h"

#include "xentar/xentar.h"

namespace Xentar {

enum {
	kDefaultMusicVolume = 5,
	kMaxMusicVolume = 9,
	kDefaultMixerVolume = 192,
	kFirstEffectOfBank1 = 0x4A,
	kFirstMessage = 100,	// of a script, the next ones have 10 more
	kLastScriptWithTexts = 0x8A,	// the voices of the next ones have no message
	kFirstScriptOfVoices2 = 0x43,	// in the directory KXV2
	kFirstScriptOfVoices3 = 0x75
};

struct VoiceVolume {
	byte script;
	const char *name;
};

static const VoiceVolume kVoiceVolumes[] = {
	{ 0x01, "1B" }, { 0x04, "1E" }, { 0x05, "2A" }, { 0x09, "2E" }, { 0x0B, "3B" }, { 0x10, "4B" }, { 0x11, "4C" },
	{ 0x13, "4E" }, { 0x16, "5C" }, { 0x18, "5E" }, { 0x1C, "6D" }, { 0x1D, "6E" }, { 0x1E, "7A" }, { 0x23, "AKA" },
	{ 0x24, "DAN1" }, { 0x25, "DAN2" }, { 0x26, "DAN5" }, { 0x27, "DAN5A" }, { 0x28, "DAN5B" }, { 0x2B, "DAN6C" }, { 0x2C, "END1" },
	{ 0x2D, "END2" }, { 0x2E, "HAKA" }, { 0x30, "HAKAB1" }, { 0x33, "HAKAB4" }, { 0x38, "HAKAB9" }, { 0x3A, "KARI" }, { 0x3B, "KARI1" },
	{ 0x3C, "KARI2" }, { 0x3D, "KARI3" }, { 0x3E, "KARI4" }, { 0x40, "KARI6" }, { 0x41, "KARI7" }, { 0x42, "KARI8" }, { 0x43, "MAC1" },
	{ 0x44, "MAC10" }, { 0x45, "MAC10B" }, { 0x46, "MAC10C" }, { 0x47, "MAC11" }, { 0x48, "MAC12" }, { 0x49, "MAC13" }, { 0x4A, "MAC1A" },
	{ 0x4B, "MAC2" }, { 0x50, "MAC2B5" }, { 0x51, "MAC3" }, { 0x52, "MAC3A" }, { 0x53, "MAC4" }, { 0x54, "MAC4A" }, { 0x55, "MAC5" },
	{ 0x5B, "MAC5F6" }, { 0x5C, "MAC6" }, { 0x5D, "MAC6B1" }, { 0x5E, "MAC6B2" }, { 0x5F, "MAC6F1" }, { 0x64, "MAC6F6" }, { 0x65, "MAC7" },
	{ 0x66, "MAC7A" }, { 0x67, "MAC8" }, { 0x68, "MAC8F1" }, { 0x6A, "MAC8F3" }, { 0x6D, "MAC8F6" }, { 0x6E, "MAC8S" }, { 0x6F, "MAC9" },
	{ 0x70, "MAC9A" }, { 0x71, "MAC9B" }, { 0x75, "SEKI1" }, { 0x76, "SEKI2" }, { 0x77, "SEKI2A" }, { 0x7A, "SHIN" }, { 0x7B, "SHIN1A" },
	{ 0x7C, "SHIN1B" }, { 0x7D, "SHIN1C" }, { 0x7E, "SHIN1D" }, { 0x7F, "SHIN1E" }, { 0x80, "SHIN1F" }, { 0x81, "SHIN1G" }, { 0x82, "SHIN1H" },
	{ 0x83, "SHIRA" }, { 0x84, "SHIRA1" }, { 0x85, "TEN1" }, { 0x86, "TEN1A" }, { 0x8A, "OPENV" }, { 0x8B, "SPK000" }, { 0x8C, "SPK001" }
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

// Volume of the music for the game, from the one of ScummVM. Their default values match:
// the music would saturate with a simple proportion
uint XentarEngine::soundGetMusicVolume() const {
	const int kSteps = kMaxMusicVolume - kDefaultMusicVolume;
	const int kRange = Audio::Mixer::kMaxMixerVolume - kDefaultMixerVolume;
	const int mixerVolume = ConfMan.getInt("music_volume");

	int volume;
	if (mixerVolume <= kDefaultMixerVolume)
		volume = (mixerVolume * kDefaultMusicVolume + kDefaultMixerVolume / 2) / kDefaultMixerVolume;
	else
		volume = kDefaultMusicVolume + ((mixerVolume - kDefaultMixerVolume) * kSteps + kRange / 2) / kRange;
	return CLIP<int>(volume, 1, kMaxMusicVolume);
}

int XentarEngine::soundGetMixerVolume(uint volume) const {
	if (volume <= kDefaultMusicVolume)
		return volume * kDefaultMixerVolume / kDefaultMusicVolume;

	return kDefaultMixerVolume + (volume - kDefaultMusicVolume) * (Audio::Mixer::kMaxMixerVolume - kDefaultMixerVolume) / (kMaxMusicVolume - kDefaultMusicVolume);
}

// Give the audio settings of ScummVM to the game: its System menu changes them too
void XentarEngine::syncSoundSettings() {
	Engine::syncSoundSettings();

	_icpScript.setCommonByte(kCommonMusicEnabled, !ConfMan.getBool("music_mute"));
	_icpScript.setCommonByte(kCommonVoicesEnabled, !ConfMan.getBool("speech_mute"));
	_icpScript.setCommonByte(kCommonEffectsEnabled, !ConfMan.getBool("sfx_mute"));
	_icpScript.setCommonVariable(kCommonMusicVolume, soundGetMusicVolume());
	musicApplyVolume();
}

void XentarEngine::soundSaveSettings() {
	ConfMan.setBool("music_mute", !_icpScript.getCommonByte(kCommonMusicEnabled));
	ConfMan.setBool("speech_mute", !_icpScript.getCommonByte(kCommonVoicesEnabled));
	ConfMan.setBool("sfx_mute", !_icpScript.getCommonByte(kCommonEffectsEnabled));

	// The volume of ScummVM is more precise: keep it when it's still the same for the game
	const uint volume = _icpScript.getCommonWord(kCommonMusicVolume);
	if (volume != soundGetMusicVolume())
		ConfMan.setInt("music_volume", soundGetMixerVolume(volume));

	syncSoundSettings();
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
	if (file)
		soundPlay(*file, Audio::Mixer::kSFXSoundType);

	return true;
}

void XentarEngine::soundPlay(Common::SeekableReadStream &file, Audio::Mixer::SoundType type) {
	Audio::AudioStream *stream = makeVocStream(file);
	if (!stream)
		return;

	_mixer->playStream(type, &_soundHandle, stream);
	_isSoundStarted = true;
}

// ICP host function 0x18
// Play the voice of a message instead of the current sound. Only the CD version has voices.
bool XentarEngine::soundPlayVoice(uint message) {
	if (!_icpScript.getCommonByte(kCommonVoicesEnabled) || !_icpScript.getCommonWord(kCommonCdVersion) || !_scriptHasTexts)
		return false;

	soundStop();

	const uint script = _icpScript.getCommonWord(kCommonScript);
	const char *name = nullptr;
	for (uint i = 0; i < ARRAYSIZE(kVoiceVolumes); ++i) {
		if (kVoiceVolumes[i].script == script)
			name = kVoiceVolumes[i].name;
	}
	if (!name)
		return false;

	uint directory = 1;
	if (script >= kFirstScriptOfVoices3)
		directory = 3;
	else if (script >= kFirstScriptOfVoices2)
		directory = 2;

	// When several messages have the same text, only one of them may have the voice
	Common::Array<uint16> messages;
	if (script > kLastScriptWithTexts)
		messages.push_back(message);
	else
		_scriptTexts.getSameMessages(message, messages);

	for (uint i = 0; i < messages.size(); ++i) {
		Common::ScopedPtr<Common::SeekableReadStream> file(_volumes.loadVoice(directory, name, (messages[i] - kFirstMessage) / 10));
		if (file) {
			soundPlay(*file, Audio::Mixer::kSpeechSoundType);
			return true;
		}
	}

	return false;
}

} // End of namespace Xentar
