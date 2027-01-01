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

#include "common/scummsys.h"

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

private:
	void resetChip();
	void resetShadow();
	void writeReg(byte reg, byte value);

	OPL::OPL *_opl;
	byte _registers[256];	///< last values written to the chip
};

} // End of namespace Xentar

#endif
