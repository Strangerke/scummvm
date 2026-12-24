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
#include "common/textconsole.h"

#include "xentar/xentar.h"

namespace Xentar {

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
	case 0xF1:
		// Fatal error. The original first goes back to the text mode
		error("%s", _icpScript.getString(args[0]).c_str());
		break;
	case 0xF3:
		// The scripts check that they run with the right engine
		result = 0x1234;
		break;
	default:
		return false;
	}

	return true;
}

} // End of namespace Xentar
