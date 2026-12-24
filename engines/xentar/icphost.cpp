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

#include "common/array.h"
#include "common/file.h"
#include "common/textconsole.h"

#include "xentar/format.h"
#include "xentar/xentar.h"

namespace Xentar {

/** Palette of the start, in the format of the pictures */
static const byte kInitialPalette[] = {
	0x00, 0x00, 0x6D, 0x07, 0xC4, 0x00, 0x63, 0x0D, 0xE3, 0x09, 0xFB, 0x0C, 0xF6, 0x0F, 0xFF, 0x0F,
	0x00, 0x00, 0x75, 0x06, 0xB7, 0x09, 0xBB, 0x09, 0x37, 0x07, 0x6A, 0x0A, 0x56, 0x05, 0x79, 0x07
};

/** Look for a file from its DOS name. The drive is ignored, as all the files are in the game directory. */
static bool fileExists(const Common::String &name) {
	Common::String path(name);
	if (path.size() >= 2 && path[1] == ':')
		path.erase(0, 2);
	if (path.hasPrefix("\\"))
		path.deleteChar(0);

	return !path.empty() && Common::File::exists(Common::Path(path, '\\'));
}

/**
 * Functions of the engine that the scripts can call.
 *
 * The arguments always have 16 bits, and the strings are near pointers.
 *
 * @return false if the function isn't implemented yet
 */
bool XentarEngine::callHostFunction(uint16 function, const Common::Array<uint16> &args, uint16 &result) {
	result = 0;

	switch (function) {
	case 0x58:
		result = textLoadForScript(args[0]);
		break;
	case 0x5C:
	case 0x61:
		result = fileExists(_icpScript.getString(args[0]));
		break;
	case 0x70:
		setPalette16(kInitialPalette);
		break;
	case 0xF1:
		// Fatal error. The original first goes back to the text mode
		error("%s", _icpScript.getString(args[0]).c_str());
		break;
	case 0xF3:
		// The scripts check that they run with the right engine
		result = 0x1234;
		break;
	case 0x1007:
		// sprintf(destination, format, ...)
		result = TextFormatter(_icpScript, args, 2).format(args[0], args[1]);
		break;
	default:
		return false;
	}

	return true;
}

} // End of namespace Xentar
