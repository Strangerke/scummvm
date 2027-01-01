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

} // End of namespace Xentar
