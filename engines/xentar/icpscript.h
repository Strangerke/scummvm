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


#ifndef XENTAR_ICPSCRIPT_H
#define XENTAR_ICPSCRIPT_H

#include "common/scummsys.h"

namespace Common {
class MemoryReadStream;
}

namespace Xentar {

class VolumeManager;

/** Errors of the script interpreter, with the values of the original */
enum IcpError {
	kIcpErrorNone = 0,
	kIcpErrorNoRoom = 0x13,		///< the script or its data don't fit in memory
	kIcpErrorBadMagic = 0x40,	///< bad signature or checksum
	kIcpErrorBadVersion = 0x41,
	kIcpErrorNoScript = 0x4B
};

/**
 * Interpreter for the ICP scripts, which are compiled from a C-like language.
 *
 * For now it only loads them: the header is checked, and the static variables
 * are initialized.
 */
class IcpScript {
public:
	IcpScript(VolumeManager &volumes);

	/**
	 * Run a script.
	 *
	 * @param script	entry of the ICP volume
	 * @param arg	argument given to the script
	 */
	IcpError run(uint script, uint16 arg);

private:
	enum {
		kCodeBufferSize = 0x7000,
		kCodeReserve = 0x80,	///< kept free for the calls
		kDataStart = 0x10,		///< so that no variable has a null address
		kDataBufferSize = 0xA00,
		kDataReserve = 0x100,	///< kept free for the stack
		kHeaderSize = 0x20
	};

	/** State of a script. These are offsets in the code or in the data buffer. */
	struct Context {
		uint16 header;		///< start of the script
		uint16 debugTable;
		uint16 codeRoom;
		uint16 codeStart;	///< the jump targets are relative to this
		uint16 codeEnd;
		uint16 pc;
		uint16 staticStart;	///< static variables of the script
		uint16 staticEnd;
		uint16 dataRoom;
		uint16 frame;		///< local variables of the current function
		uint16 sp;			///< the stack grows upwards, after the static variables
		uint16 arg;
		uint16 includeNames;	///< names of the source files
		uint16 includeIndex;	///< current source file, 0xFFFF when there are no names
		uint16 line;
	};

	void resetContext(uint16 arg);
	IcpError loadScript(uint script);
	IcpError readVolEntry(uint entry);
	IcpError checkHeader();
	void initData();
	void initRelocNear(Common::MemoryReadStream &records, uint16 offset, uint count);

	/** Address in the data buffer of size bytes of static variables. */
	byte *getStatic(uint16 offset, uint size);

	VolumeManager &_volumes;
	Context _context;
	byte _code[kCodeBufferSize];
	byte _data[kDataStart + kDataBufferSize];
};

} // End of namespace Xentar

#endif
