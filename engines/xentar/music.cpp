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

#include "common/config-manager.h"
#include "common/ptr.h"
#include "common/stream.h"
#include "common/textconsole.h"

#include "xentar/mdpc.h"
#include "xentar/xentar.h"

namespace Xentar {

enum {
	kPlayAtOnce = 0xFFFF,
	kPlayWithFade = 0xBFFF
};

static const byte kMasterVolumes[] = { 0x0F, 0x1C, 0x22, 0x28, 0x2E, 0x34, 0x3E, 0x48, 0x52, 0x5C, 0x64, 0x6C, 0x74 };

// Start the driver, and load the voices of its instruments
void XentarEngine::musicInit() {
	_mdpc = new MdpcDriver();
	if (!_mdpc->init()) {
		warning("XentarEngine::musicInit: No OPL emulator, the game has no music");
		delete _mdpc;
		_mdpc = nullptr;
		return;
	}

	Common::ScopedPtr<Common::SeekableReadStream> voices(_volumes.load(kVolEmi, 0));
	if (voices)
		_mdpc->loadVoices(*voices);
}

void XentarEngine::musicMarkStopped() {
	_loadedSong = 0;
}

void XentarEngine::musicSetCurrent(int song) {
	if (song >= 0)
		_icpScript.setCommonVariable(kCommonCurrentSong, song);
}

// ICP host function 0x22
// Load a song instead of the current one. 0 only stops it, and a negative number does nothing.
int XentarEngine::musicLoad(int song) {
	if (song < 0)
		return song;

	musicStop();
	if (song > 0 && _mdpc) {
		Common::ScopedPtr<Common::SeekableReadStream> file(_volumes.load(kVolEmi, song));
		if (file)
			_mdpc->loadSong(*file);
	}

	return song;
}

// ICP host function 0x10A
// Play a song, but keep the number of the one of the place
void XentarEngine::musicChange(int song) {
	if (_jingleVolume == kJingleVolumeRestore) {
		musicApplyVolume();
		_jingleVolume = kJingleVolumeNone;
	}

	if (song == _loadedSong)
		return;

	if (musicLoad(song) > 0 && _icpScript.getCommonByte(kCommonMusicEnabled) && _mdpc)
		_mdpc->play(kPlayAtOnce, 0);
}

// ICP host function 0x1D
void XentarEngine::musicPlay(int song) {
	musicChange(song);
	musicSetCurrent(song);
}

// ICP host function 0x1F
void XentarEngine::musicPlayFade(int song, uint speed) {
	if (musicLoad(song) <= 0)
		return;

	if (_icpScript.getCommonByte(kCommonMusicEnabled) && _mdpc)
		_mdpc->play(kPlayWithFade, speed);
	musicSetCurrent(song);
}

// ICP host function 0x1E
void XentarEngine::musicStop() {
	if (_mdpc)
		_mdpc->stop(kPlayAtOnce, 0);
	musicMarkStopped();
}

// ICP host function 0x20
void XentarEngine::musicFadeOut(uint speed) {
	if (_mdpc && _mdpc->isPlaying())
		_mdpc->stop(kPlayWithFade, speed);
	musicMarkStopped();
}

// ICP host function 0x27
void XentarEngine::musicFadeOutSlow() {
	musicFadeOut(4000);
}

// ICP host function 0x21
// Wait for the end of the music, or for a key
void XentarEngine::musicWaitFade() {
	while (_mdpc && _mdpc->isPlaying() && !shouldQuit()) {
		if (inputGet())
			break;
		gameIdle();
	}
}

// ICP host function 0xE7
// The lowest volume of the original is not silent, but the one of ScummVM is
void XentarEngine::musicApplyVolume() {
	const uint volume = MIN<uint>(_icpScript.getCommonWord(kCommonMusicVolume), ARRAYSIZE(kMasterVolumes) - 1);
	if (_mdpc)
		_mdpc->masterFade(ConfMan.getInt("music_volume") > 0 ? kMasterVolumes[volume] : 0, 0);
}

// ICP host function 0x26
// Play a song until musicPop(), which can wait for its end
void XentarEngine::musicPushEx(int song, bool wait) {
	_songStackWaits = (_songStackWaits << 1) | (wait ? 1 : 0);
	_songStack[_songStackPos] = _icpScript.getCommonWord(kCommonCurrentSong);
	_songStackPos = (_songStackPos + 1) % ARRAYSIZE(_songStack);
	musicChange(song);
}

// ICP host function 0x24
void XentarEngine::musicPush(int song) {
	musicPushEx(song, false);
}

// ICP host function 0x25
// Go back to the song that was played before musicPushEx()
void XentarEngine::musicPop() {
	const bool wait = (_songStackWaits & 1) != 0;
	_songStackWaits >>= 1;
	if (wait)
		musicWaitFade();

	_songStackPos = (_songStackPos + ARRAYSIZE(_songStack) - 1) % ARRAYSIZE(_songStack);
	musicChange((int8)_songStack[_songStackPos]);
}

// ICP host function 0x28
void XentarEngine::musicPlayBattle() {
	musicPushEx(0x2B, true);
}

// ICP host function 0x23
// Play the song of a place, or the one that depends on what happens there
void XentarEngine::musicPlayArea(int song) {
	const uint kSong7 = 7;
	const uint kSong24 = 24;
	const uint currentSong = _icpScript.getCommonWord(kCommonCurrentSong);

	if (_icpScript.getCommonByte(kCommonNoFightsItem)) {
		song = 4;
		if (_icpScript.getCommonByte(kCommonGameLoaded))
			_loadedSong = -1;
	} else if (_icpScript.getCommonByte(kCommonGameLoaded)) {
		if (_icpScript.getCommonWord(kCommonPlaceType) == 1 && (currentSong == kSong7 || currentSong == kSong24))
			song = currentSong;
		_loadedSong = -1;
	} else {
		switch ((int8)_icpScript.getCommonByte(kCommonAreaMusic)) {
		case 1:
			song = kSong24;
			break;
		case 2:
			song = kSong7;
			break;
		case 3:
			song = currentSong;
			break;
		default:
			break;
		}
	}

	if (_icpScript.getCommonByte(kCommonDeferMusic))
		_icpScript.setCommonVariable(kCommonNextMusic, song);
	else
		musicPlay(song);
}

// ICP host function 0x100
// Play a jingle, louder than the music. It belongs to the sound effects: their setting enables it.
void XentarEngine::musicPlayJingle(int song, bool push) {
	const byte isMusicEnabled = _icpScript.getCommonByte(kCommonMusicEnabled);
	const bool isEnabled = _icpScript.getCommonByte(kCommonEffectsEnabled) != 0;
	_icpScript.setCommonByte(kCommonMusicEnabled, 1);

	if (isEnabled) {
		const uint volume = _icpScript.getCommonWord(kCommonMusicVolume);
		_icpScript.setCommonVariable(kCommonMusicVolume, volume + 3);
		musicApplyVolume();
		_icpScript.setCommonVariable(kCommonMusicVolume, volume);
		_jingleVolume = kJingleVolumeSet;
	} else {
		song = 0;
	}

	if (push)
		musicPushEx(song, true);
	else
		musicChange(song);
	musicMarkStopped();

	if (isEnabled)
		_jingleVolume = kJingleVolumeRestore;
	_icpScript.setCommonByte(kCommonMusicEnabled, isMusicEnabled);
}

} // End of namespace Xentar
