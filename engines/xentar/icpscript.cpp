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


#include "common/debug.h"
#include "common/endian.h"
#include "common/memstream.h"
#include "common/ptr.h"
#include "common/textconsole.h"

#include "xentar/icpscript.h"
#include "xentar/vol.h"

namespace Xentar {

IcpScript::IcpScript(VolumeManager &volumes) : _volumes(volumes), _context() {
	memset(_code, 0, sizeof(_code));
	memset(_data, 0, sizeof(_data));
}

void IcpScript::resetContext(uint16 arg) {
	_context.arg = arg;
	_context.header = 0;
	_context.codeRoom = kCodeBufferSize - kCodeReserve;
	_context.staticStart = kDataStart;
	_context.dataRoom = kDataBufferSize - kDataReserve;
}

IcpError IcpScript::run(uint script, uint16 arg) {
	resetContext(arg);

	const IcpError result = loadScript(script);
	if (result != kIcpErrorNone)
		return result;

	// TODO: Execute the script
	return kIcpErrorNone;
}

// The original can also load a script from its own file, but the game doesn't use it
IcpError IcpScript::loadScript(uint script) {
	const IcpError result = readVolEntry(script);
	if (result != kIcpErrorNone)
		return result;

	return checkHeader();
}

IcpError IcpScript::readVolEntry(uint entry) {
	Common::ScopedPtr<Common::SeekableReadStream> stream(_volumes.load(kVolIcp, entry));
	if (!stream)
		return kIcpErrorNoScript;

	if (stream->size() > _context.codeRoom)
		return kIcpErrorNoRoom;

	stream->read(_code + _context.header, stream->size());
	return kIcpErrorNone;
}

IcpError IcpScript::checkHeader() {
	const byte *header = _code + _context.header;

	if (READ_BE_UINT16(header) != MKTAG16('I', 'C'))
		return kIcpErrorBadMagic;
	if (READ_LE_UINT16(header + 2) != 2)
		return kIcpErrorBadVersion;

	byte checksum = 0;
	for (int i = 0; i < kHeaderSize; ++i)
		checksum += header[i];
	if (checksum != 0)
		return kIcpErrorBadMagic;

	_context.debugTable = _context.header + READ_LE_UINT16(header + 0x0C);

	const uint16 staticSize = READ_LE_UINT16(header + 6);
	if (staticSize >= _context.dataRoom)
		return kIcpErrorNoRoom;

	_context.staticEnd = _context.staticStart + staticSize;
	_context.frame = _context.staticEnd;
	_context.sp = _context.staticEnd;

	_context.codeStart = _context.header + READ_LE_UINT16(header + 0x10);
	_context.pc = _context.codeStart + READ_LE_UINT16(header + 0x0A);
	_context.codeEnd = _context.codeStart + READ_LE_UINT16(header + 8);

	_context.includeNames = _context.header + READ_LE_UINT16(header + 0x14);
	_context.includeIndex = READ_LE_UINT16(header + 0x16) ? 0 : 0xFFFF;
	_context.line = 1;

	debug(3, "Script: code %04X-%04X, pc %04X, %u bytes of static data",
		_context.codeStart, _context.codeEnd, _context.pc, staticSize);

	initData();
	return kIcpErrorNone;
}

void IcpScript::initData() {
	memset(_data + _context.staticStart, 0, _context.staticEnd - _context.staticStart);

	Common::MemoryReadStream records(_code, kCodeBufferSize);
	records.seek(_context.header + READ_LE_UINT16(_code + _context.header + 0x12));

	uint16 offset;
	while ((offset = records.readUint16LE()) != 0xFFFF) {
		const byte flags = records.readByte();
		const uint sizeShift = flags & 3;

		if (records.eos())
			error("IcpScript::initData: Unexpected end of the script");

		if (!(flags & 0xC0)) {
			// One value
			if (flags & 0x20) {
				// Pointer to relocate: near, or far with the segment left as it is
				byte *dst = getStatic(offset, sizeShift == 1 ? 2 : 4);
				WRITE_LE_UINT16(dst, records.readUint16LE() + _context.staticStart);
				if (sizeShift != 1)
					records.read(dst + 2, 2);
			} else {
				records.read(getStatic(offset, 1 << sizeShift), 1 << sizeShift);
			}
			continue;
		}

		// Array of values
		uint count = records.readByte();
		if (flags & 0x40)
			count |= records.readByte() << 8;

		if (!(flags & 0x20))
			records.read(getStatic(offset, count << sizeShift), count << sizeShift);
		else if (!(flags & 2))
			initRelocNear(records, offset, count);
		else
			error("IcpScript::initData: Far pointers aren't used by the game");
	}
}

// The pointers come after an array of bits, which are set for the ones to relocate
void IcpScript::initRelocNear(Common::MemoryReadStream &records, uint16 offset, uint count) {
	const uint bitsPos = records.pos();
	records.skip((count + 7) / 8);

	byte *dst = getStatic(offset, count * 2);
	for (uint i = 0; i < count; ++i) {
		uint16 value = records.readUint16LE();
		if (_code[bitsPos + i / 8] & (0x80 >> (i & 7)))
			value += _context.staticStart;
		WRITE_LE_UINT16(dst + i * 2, value);
	}
}

byte *IcpScript::getStatic(uint16 offset, uint size) {
	// The original doesn't check this
	if (offset + size > (uint)(_context.staticEnd - _context.staticStart))
		error("IcpScript::getStatic: %u bytes at %04X are out of the static data", size, offset);

	return _data + _context.staticStart + offset;
}

} // End of namespace Xentar
