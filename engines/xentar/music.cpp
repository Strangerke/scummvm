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

} // End of namespace Xentar
