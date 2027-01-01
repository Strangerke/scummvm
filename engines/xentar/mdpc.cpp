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

#include "audio/fmopl.h"

#include "xentar/mdpc.h"

namespace Xentar {

enum {
	kRegTest = 0x01,
	kRegCsm = 0x08,
	kRegLevel = 0x40,

	kWaveformSelect = 0x20,	///< in kRegTest
	kLevelMask = 0x3F		///< in kRegLevel, 0x3F is silent
};

MdpcDriver::MdpcDriver() : _opl(nullptr), _registers() {
}

MdpcDriver::~MdpcDriver() {
	delete _opl;
}

bool MdpcDriver::init() {
	_opl = OPL::Config::create();
	if (!_opl || !_opl->init())
		return false;

	resetChip();

	return true;
}

void MdpcDriver::resetChip() {
	for (uint reg = 0; reg < 4; ++reg)
		writeReg(reg, 0);
	writeReg(kRegCsm, 0);

	resetShadow();
	writeReg(kRegTest, kWaveformSelect);
}

// Forget the values of the registers
void MdpcDriver::resetShadow() {
	memset(_registers, 0, sizeof(_registers));
	memset(_registers + kRegLevel, kLevelMask, 0x20);
}

void MdpcDriver::writeReg(byte reg, byte value) {
	_registers[reg] = value;
	_opl->writeReg(reg, value);
}

} // End of namespace Xentar
