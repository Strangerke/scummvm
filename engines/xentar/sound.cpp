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
#include "common/stream.h"

#include "xentar/xentar.h"

namespace Xentar {

enum {
	kFirstEffectOfBank1 = 0x4A
};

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

	// TODO: Play the silences and the repeated parts of the VOC files, that the decoder ignores
	Common::SeekableReadStream *file = _volumes.load(volume, effect);
	Audio::AudioStream *stream = file ? Audio::makeVOCStream(file, Audio::FLAG_UNSIGNED, DisposeAfterUse::YES) : nullptr;
	if (stream) {
		_mixer->playStream(Audio::Mixer::kSFXSoundType, &_soundHandle, stream);
		_isSoundStarted = true;
	}

	return true;
}

} // End of namespace Xentar
