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
#include "common/debug.h"
#include "common/endian.h"
#include "common/memstream.h"
#include "common/ptr.h"
#include "common/system.h"
#include "common/textconsole.h"

#include "xentar/icpscript.h"
#include "xentar/vol.h"
#include "xentar/xentar.h"

namespace Xentar {

/** Tokens of the expressions. The ones below 0x80 are operands. */
enum {
	kTokenMul = 0x80,			// first of the binary operators
	kTokenIndex = 0x8C,			// [
	kTokenAssign = 0x90,
	kTokenMulAssign = 0x91,		// first of the compound assignments
	kTokenLess = 0xA0,			// first of the comparisons
	kTokenLogicalAnd = 0xA6,
	kTokenLogicalOr = 0xA7,
	kTokenDereference = 0xB0,	// first of the prefix operators
	kTokenAddressOf = 0xB1,
	kTokenNegate = 0xB2,
	kTokenNot = 0xB3,
	kTokenLogicalNot = 0xB4,
	kTokenIncrement = 0xB5,
	kTokenDecrement = 0xB6,
	kTokenCast = 0xB7,			// last of the prefix operators, but for the unary plus
	kTokenUnaryPlus = 0xB8,
	kTokenEnd = 0xBC,
	kTokenNextArg = 0xBD,
	kTokenOpen = 0xC0,			// (
	kTokenCall = 0xC1,
	kTokenClose = 0xC2,			// )
	kTokenCloseIndex = 0xC3,	// ]
	kTokenEndCall = 0xC4,
	kTokenCallBuiltin = 0xC5,
	kTokenEndCallBuiltin = 0xC6,
	kTokenCondition = 0xC7,		// ?
	kTokenElse = 0xC8,			// :
	kTokenStart = 0xCC			// only on the stack
};

/** Size of the operands, by type. The first 8 are also the sizes of the elements. */
static const byte kTypeSizes[32] = {
	1, 1, 2, 2, 4, 4, 4, 1,		// char, short and long, signed then unsigned
	2, 2, 2, 2, 2, 2, 2, 2,		// near pointers to the previous types
	4, 4, 4, 4, 4, 4, 4, 4,		// far pointers
	2, 2, 2, 2, 2, 2, 4, 1		// arrays
};

/** Statements that the calls look for */
enum {
	kStatementEnter = 0xE5,
	kStatementLine = 0xEC
};

static const uint kScriptTown3 = 0x51;

/** Functions of the interpreter that the scripts can call */
enum {
	kBuiltinCallScript = 0x01,
	kBuiltinChainScript = 0x03,
	kBuiltinCallHost = 0x19,	// its first argument is the number of a host function
	kBuiltinRandom = 0x50,
	kBuiltinStrcpy = 0x51,
	kBuiltinStrcat = 0x52,
	kBuiltinStrlen = 0x53,
	kBuiltinStrcmp = 0x54,
	kBuiltinStrchr = 0x55,
	kBuiltinMemcpy = 0x56,
	kBuiltinMemset = 0x57,
	kBuiltinCount = 0x59
};

/** Number of binary operators, and of compound assignments */
static const uint kBinaryCount = 12;

/** Bits of the priorities */
enum {
	kPriorityLevel = 0x0F,		// 1 is applied first
	kPriorityPrefix = 0x10,
	kPriorityRightToLeft = 0x40
};

/** Priorities of the tokens from 0x80. The operators on the stack aren't applied when it is 0. */
static const byte kPriorities[0x50] = {
	0x82, 0x82, 0x82, 0x83, 0x83, 0x84, 0x84, 0x84,		// * / % + - << >> rol
	0x84, 0x87, 0x88, 0x89, 0x8F, 0x00, 0x00, 0x00,		// ror & ^ | [
	0x4E, 0x4E, 0x4E, 0x4E, 0x4E, 0x4E, 0x4E, 0x4E,		// assignments
	0x4E, 0x4E, 0x4E, 0x4E, 0x4E, 0x00, 0x00, 0x00,
	0x25, 0x25, 0x25, 0x25, 0x26, 0x26, 0x2A, 0x2B,		// < <= > >= == != && ||
	0x2B, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,		// ^^
	0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x11,		// prefix operators
	0x11, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x0D,		// ?
	0x0C, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00		// :
};

IcpScript::IcpScript(XentarEngine *engine, VolumeManager &volumes) : _engine(engine), _volumes(volumes), _context(), _pc(0), _sp(0), _value(),
	_result(0), _running(false), _linePending(false), _error(kIcpErrorNone), _errorPos(0), _randomSeed(0) {
	memset(_code, 0, sizeof(_code));
	memset(_data, 0, sizeof(_data));
	initCommonVariables();
}

uint32 IcpScript::loadData(Common::SeekableReadStream &stream, uint16 segment, uint16 offset, uint32 size) {
	if (segment != kDataSegment || size > sizeof(_data) - offset)
		error("IcpScript::loadData: Can't load %u bytes at %04X:%04X", size, segment, offset);

	return stream.read(_data + offset, size);
}

uint16 IcpScript::nearAlloc(uint size) {
	// Use the first free space that is large enough
	uint start = kHeapStart;
	uint i = 0;
	for (; i < _heap.size() && _heap[i].start - start < size; ++i)
		start = _heap[i].start + _heap[i].size;

	if (kHeapEnd - start < size)
		error("IcpScript::nearAlloc: Not enough memory for %u bytes", size);

	const HeapBlock block = { start, size };
	_heap.insert_at(i, block);
	return start;
}

void IcpScript::nearFree(uint16 pointer) {
	if (pointer == 0)
		return;

	for (uint i = 0; i < _heap.size(); ++i) {
		if (_heap[i].start == pointer) {
			_heap.remove_at(i);
			return;
		}
	}
	warning("IcpScript::nearFree: No memory allocated at %04X", pointer);
}

Common::String IcpScript::getString(uint16 offset) const {
	const byte *start = _data + offset;
	const byte *end = (const byte *)memchr(start, 0, sizeof(_data) - offset);
	return Common::String((const char *)start, end ? end - start : 0);
}

void IcpScript::resetContext(uint16 arg) {
	_context.arg = arg;
	_context.header = 0;
	_context.callStackStart = kCodeBufferSize;
	_context.callStackTop = kCodeBufferSize;
	_context.codeRoom = kCodeBufferSize - kCodeReserve;
	_context.staticStart = kDataStart;
	_context.dataRoom = kDataBufferSize - kDataReserve;
	_callers.clear();
}

IcpError IcpScript::run(uint script, uint16 arg) {
	resetContext(arg);

	const IcpError result = loadScript(script);
	if (result != kIcpErrorNone)
		return result;

	return execute();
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
	if (entry == kScriptTown3)
		fixTownScript108(stream->size());
	return kIcpErrorNone;
}

// In the scripts of the version 1.08, a town could get the characters of a later part of the game.
// This is the fix of the version 1.08A, in the same number of bytes.
void IcpScript::fixTownScript108(uint32 size) {
	const uint kOffset = 0x91B;	// from the start of the script

	// if (!flag[0xC0]) sequence = !flag[0xA1] ? 0x6C : 0x6A; else sequence = 0x6D;
	static const byte kOldCode[] = {
		0xE0, 0xB4, 0x41, 0x32, 0x00, 0x8C, 0x61, 0xC0, 0xC3, 0xBC, 0xEA, 0x7A, 0x08, 0xEC, 0x00, 0x1D,
		0x00, 0xE0, 0x22, 0x10, 0x00, 0x90, 0x62, 0x6A, 0x00, 0xBC, 0xEC, 0x00, 0x1E, 0x00, 0xE0, 0xB4,
		0x41, 0x32, 0x00, 0x8C, 0x61, 0xA1, 0xC3, 0xBC, 0xEA, 0x73, 0x08, 0xEC, 0x00, 0x1E, 0x00, 0xE0,
		0x22, 0x10, 0x00, 0x90, 0x62, 0x6C, 0x00, 0xBC, 0xEC, 0x00, 0x1F, 0x00, 0xE3, 0x87, 0x08
	};
	// if (!flag[0xA1]) sequence = 0x6C; else if (!flag[0xC0]) sequence = 0x6A; else sequence = 0x6D;
	static const byte kNewCode[] = {
		0xE0, 0xB4, 0x41, 0x32, 0x00, 0x8C, 0x61, 0xA1, 0xC3, 0xBC, 0xEA, 0x58, 0x08, 0xEC, 0x00, 0x1D,
		0x00, 0xE0, 0x22, 0x10, 0x00, 0x90, 0x62, 0x6C, 0x00, 0xBC, 0xE3, 0x87, 0x08, 0xEC, 0x00, 0x1E,
		0x00, 0xE0, 0xB4, 0x41, 0x32, 0x00, 0x8C, 0x61, 0xC0, 0xC3, 0xBC, 0xEA, 0x7A, 0x08, 0xEC, 0x00,
		0x1E, 0x00, 0xE0, 0x22, 0x10, 0x00, 0x90, 0x62, 0x6A, 0x00, 0xBC, 0xE3, 0x87, 0x08, 0xE7
	};

	byte *code = _code + _context.header + kOffset;
	if (size >= kOffset + sizeof(kOldCode) && !memcmp(code, kOldCode, sizeof(kOldCode)))
		memcpy(code, kNewCode, sizeof(kNewCode));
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

	_errorPos = 0;
	_result = 0;
	_running = false;
	_linePending = false;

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

IcpError IcpScript::execute() {
	_error = kIcpErrorNone;
	startScript();
	mainLoop();

	return _error;
}

/** Go to the start of the script that was just loaded. */
void IcpScript::startScript() {
	_running = true;
	_pc = _context.pc;
	_sp = _context.sp;

	// The argument of the script is pushed as a signed 32-bit value
	WRITE_LE_UINT32(_data + _sp, (int32)(int16)_context.arg);
	_sp += 4;
	_context.frameArgs = 0;
}

/** Replace the current script, and the ones that called it. */
void IcpScript::chainScript(uint script, uint16 arg) {
	_context.pc = _pc;
	resetContext(arg);

	const IcpError result = loadScript(script);
	if (result != kIcpErrorNone)
		stop(result);
	else
		startScript();
}

IcpError IcpScript::runNested(uint script, uint16 arg) {
	const Common::Array<Context> callers = _callers;
	const Context context = _context;
	const Value value = _value;
	const uint16 pc = _pc;
	const uint16 sp = _sp;
	const uint16 result = _result;
	const bool linePending = _linePending;

	_error = kIcpErrorNone;
	callScript(script, arg);
	// Without a caller, the interpreter stops at the end of the script
	_callers.clear();
	mainLoop();
	const IcpError error = _error;

	_callers = callers;
	_context = context;
	_value = value;
	_pc = pc;
	_sp = sp;
	_result = result;
	_linePending = linePending;
	_error = kIcpErrorNone;
	_running = true;
	return error;
}

/** Run another script, then come back to the current one. */
void IcpScript::callScript(uint script, uint16 arg) {
	if (_callers.size() >= kMaxNestedScripts) {
		stop(kIcpErrorTooManyScripts);
		return;
	}

	_context.pc = _pc;
	_context.sp = _sp;
	_context.arg = arg;
	_callers.push_back(_context);

	// The code of the new script replaces the debug table of the current one
	_context.header = _context.debugTable;
	_context.callStackStart = _context.callStackTop;
	if (_context.callStackStart <= _context.header + kCodeReserve) {
		stop(kIcpErrorNoCodeRoom);
		return;
	}
	_context.codeRoom = _context.callStackStart - _context.header - kCodeReserve;

	// Its data is after the stack of the current one
	_context.staticStart = _sp + 1;
	if (kDataEnd <= _context.staticStart + kDataReserve) {
		stop(kIcpErrorNoDataRoom);
		return;
	}
	_context.dataRoom = kDataEnd - _context.staticStart - kDataReserve;

	const IcpError result = loadScript(script);
	if (result != kIcpErrorNone)
		stop(result);
	else
		startScript();
}

void IcpScript::mainLoop() {
	while (_running) {
		if (_linePending) {
			_linePending = false;
			traceLine();
		}

		if (_pc < _context.codeStart || _pc >= _context.codeEnd) {
			--_pc;
			stop(kIcpErrorBadPc);
			break;
		}

		_context.pc = _pc;

		const byte statement = fetchByte();
		switch (statement) {
		case 0xE0:
			opExpression();
			break;
		case 0xE1:
			opIf();
			break;
		case 0xE2:
			opSwitch();
			break;
		case 0xE3:
			opGoto();
			break;
		case 0xE4:
			opShortGoto();
			break;
		case kStatementEnter:
			opEnter();
			break;
		case 0xE6:
			opReturn();
			break;
		case 0xE7:
			// Does nothing
			break;
		case 0xE8:
			opClear();
			break;
		case 0xE9:
			opJumpIfTrue();
			break;
		case 0xEA:
			opJumpIfFalse();
			break;
		case 0xEB:
			opSkip();
			break;
		case kStatementLine:
			opLine();
			break;
		default:
			if (statement > 0xEC) {
				--_pc;
				stop(kIcpErrorBadStatement);
			} else {
				// The other values continue the expression with the current value
				--_pc;
				exprLoop(false);
			}
			break;
		}
	}
}

// The original prints this on the screen, only in its debug mode
void IcpScript::traceLine() {
	const char *name = "DMYNAME";
	if (_context.includeIndex != 0xFFFF)
		name = (const char *)_code + _context.header + readCode16(_context.includeNames + _context.includeIndex * 2);

	debug(5, "$%4X %s #%u", _pc - _context.codeStart, name, _context.line);
}

void IcpScript::stop(IcpError error) {
	_error = error;
	_errorPos = _pc - _context.pc;
	_running = false;
}

void IcpScript::endScript() {
	_result = _value.low;
	setIntResult(_result);
	debug(3, "End of the script, result %d", (int16)_result);

	if (_callers.empty()) {
		stop(kIcpErrorNone);
		return;
	}

	// Go back to the calling script. The call was in an expression, which
	// continues with the result
	_context = _callers.back();
	_callers.pop_back();
	_pc = _context.pc;
	_sp = _context.sp;
	exprLoop(false);
}

void IcpScript::setIntResult(int16 result) {
	_value.low = result;
	_value.high = result < 0 ? 0xFFFF : 0;
	_value.flags = kValueConstant | kValueSigned;
}

void IcpScript::setWordResult(uint16 result) {
	_value.setLong(result);
	_value.flags = kValueConstant;
}

/** The result is a far pointer to bytes. */
void IcpScript::setPointerResult(uint16 segment, uint16 offset) {
	_value.low = offset;
	_value.high = segment;
	_value.size = 4;
	_value.elementSize = 1;
	_value.flags = kValueNear | kValueFar | kValueTemporary;
}

void IcpScript::opExpression() {
	pushByte(kTokenStart);
	exprLoop(true);
}

void IcpScript::opIf() {
	const uint16 thenTarget = fetchUint16();
	const uint16 elseTarget = fetchUint16();
	_pc = _context.codeStart + (testValue(_value) ? thenTarget : elseTarget);
}

void IcpScript::opSwitch() {
	const byte size = fetchByte();
	uint16 table = _context.codeStart + fetchUint16();
	const uint16 defaultPc = _context.codeStart + fetchUint16();

	// The table has the number of cases, their values, then their targets
	const uint16 count = readCode16(table);
	table += 2;
	const uint16 targets = table + (size == 1 ? count : count * 2);

	for (uint i = 0; i < count; ++i) {
		const bool found = size == 1 ? (readCode16(table + i) & 0xFF) == (_value.low & 0xFF) :
			readCode16(table + i * 2) == _value.low;
		if (found) {
			_pc = _context.codeStart + readCode16(targets + i * 2);
			return;
		}
	}

	_pc = defaultPc;
}

void IcpScript::opGoto() {
	_pc = _context.codeStart + fetchUint16();
}

void IcpScript::opShortGoto() {
	const int8 distance = (int8)fetchByte();
	_pc += distance;
}

void IcpScript::opEnter() {
	const uint16 argsSize = fetchUint16();
	if (_context.callStackTop != _context.callStackStart)
		_context.frameArgs = argsSize + readCode16(_context.callStackTop + 2) - _sp;

	_context.frame = _sp;

	const uint16 localsSize = fetchUint16();
	const uint16 sp = (_sp + localsSize + 1) & ~1;
	if (sp >= kDataEnd) {
		stop(kIcpErrorNoLocalsRoom);
		return;
	}
	_sp = sp;
}

void IcpScript::opReturn() {
	const uint16 call = _context.callStackTop;
	if (call >= _context.callStackStart) {
		endScript();
		return;
	}

	_context.callStackTop += kCallFrameSize;
	_context.frameArgs = readCode16(call + 6);
	_context.frame = readCode16(call + 4);
	_sp = readCode16(call + 2);
	_pc = readCode16(call);

	// The call was in an expression, which continues with the returned value
	exprLoop(false);
}

void IcpScript::opClear() {
	_value.low = 0;
	_value.high = 0;
	_value.offset = 0;
	_value.segment = 0;
	_value.size = 1;
	_value.elementSize = 1;
	_value.flags = kValueConstant;
	_value.op = 0xCD;
}

void IcpScript::opJumpIfTrue() {
	const uint16 target = fetchUint16();
	if (testValue(_value))
		_pc = _context.codeStart + target;
}

void IcpScript::opJumpIfFalse() {
	const uint16 target = fetchUint16();
	if (!testValue(_value))
		_pc = _context.codeStart + target;
}

// The compiler adds this after a return, to skip the one at the end of the function
void IcpScript::opSkip() {
	++_pc;
}

void IcpScript::opLine() {
	_context.includeIndex = fetchByte();
	_context.line = fetchUint16();
	_linePending = true;
	updateClocks();
}

/**
 * Update the counters that the scripts read to wait. In the original, it's done
 * by the timer interrupt.
 */
void IcpScript::updateClocks() {
	const uint32 clock = (uint32)((uint64)g_system->getMillis() * 1024 / 1000);

	setCommonVariable(kCommonClock64, clock / 16);
	setCommonVariable(kCommonClock256, clock / 4);
	setCommonVariable(kCommonClock1024, clock);
}

/**
 * Evaluate an expression.
 *
 * The operators wait on the stack, each one after its left operand, until the
 * priority of the next ones is known.
 */
void IcpScript::exprLoop(bool operandNext) {
	bool goOn;
	do {
		goOn = operandNext ? parseOperand(operandNext) : parseOperator(operandNext);
	} while (goOn && _running);
}

// Read an operand, or something in front of it. Returns false at the end of the expression.
bool IcpScript::parseOperand(bool &operandNext) {
	const byte token = fetchByte();

	if (token < 0x80) {
		pushOperand(token);
		if (!_running)
			return false;

		if (peekByte() == kTokenIndex) {
			pushValue();
			pushByte(fetchByte());
		} else {
			operandNext = false;
		}
		return true;
	}

	switch (token) {
	case kTokenCall:
		pushCallFrame(_context.codeStart + fetchUint16());
		break;
	case kTokenCallBuiltin:
		pushCallFrame(fetchByte());
		break;
	case kTokenEndCall:
		// No argument. The expression will continue when the function returns
		--_sp;
		enterFunction();
		return false;
	case kTokenEndCallBuiltin:
		--_sp;
		finishBuiltinCall();
		operandNext = false;
		break;
	case kTokenCast:
		// The type, then the operator
		pushByte(fetchByte());
		pushByte(token);
		break;
	case kTokenEnd:
		// Empty expression: remove the marker
		--_sp;
		return false;
	default:
		pushByte(token);
		break;
	}

	return true;
}

// Read what follows an operand. Returns false at the end of the expression.
bool IcpScript::parseOperator(bool &operandNext) {
	if (peekByte() == kTokenOpen) {
		pushValue();
		pushByte(fetchByte());
		return true;
	}

	applyUnary();

	const byte token = fetchByte();
	switch (token) {
	case kTokenClose:
		reduceUntil(kTokenOpen);
		return true;
	case kTokenCloseIndex:
		reduceUntil(kTokenIndex);
		if (!_running)
			return false;

		applyIndex();
		return true;
	case kTokenNextArg:
		reduceUntil(kTokenCall);
		if (!_running)
			return false;

		pushArgument();
		pushByte(kTokenCall);
		operandNext = true;
		return true;
	case kTokenEndCall:
		reduceUntil(kTokenCall);
		if (!_running)
			return false;

		// The expression will continue when the function returns
		pushArgument();
		enterFunction();
		return false;
	case kTokenEndCallBuiltin:
		reduceUntil(kTokenCall);
		if (!_running)
			return false;

		pushArgument();
		return finishBuiltinCall();
	case kTokenCondition: {
		reduceByPrecedence(token);
		if (!_running)
			return false;

		// Go on with one of the two operands
		const uint16 target = fetchUint16();
		if (!testValue(_value))
			_pc = _context.codeStart + target;

		operandNext = true;
		return true;
	}
	case kTokenElse:
		// End of the first operand: jump over the second one
		reduceByPrecedence(token);
		if (!_running)
			return false;

		_pc = _context.codeStart + readCode16(_pc);
		return true;
	case kTokenEnd:
		reduceUntil(kTokenStart);
		return false;
	default:
		if (token < 0x80 || token > 0xDF) {
			stop(kIcpErrorSyntax);
			return false;
		}

		reduceByPrecedence(token);
		if (!_running)
			return false;

		pushValue();
		pushByte(token);
		operandNext = true;
		return true;
	}
}

/**
 * Start a call. The target is an address, or the number of a builtin function.
 *
 * The arguments will be on the stack from the current position, with 4 bytes each.
 * The token that marks the call stays after the last one until the end of the call.
 */
void IcpScript::pushCallFrame(uint16 target) {
	// The original doesn't check this
	if (_context.callStackTop < _context.codeEnd + kCallFrameSize)
		error("IcpScript::pushCallFrame: Too many nested calls");

	_context.callStackTop -= kCallFrameSize;

	byte *frame = _code + _context.callStackTop;
	WRITE_LE_UINT16(frame, target);
	WRITE_LE_UINT16(frame + 2, _sp);
	WRITE_LE_UINT16(frame + 4, _context.frame);
	WRITE_LE_UINT16(frame + 6, _context.frameArgs);

	pushByte(kTokenCall);
}

void IcpScript::pushArgument() {
	pushUint16(_value.low);
	pushUint16(_value.high);
}

// Jump to a function of the script. The call frame keeps the address to return to.
void IcpScript::enterFunction() {
	const uint16 target = readCode16(_context.callStackTop);
	WRITE_LE_UINT16(_code + _context.callStackTop, _pc);
	_pc = target;

	if (peekByte() == kStatementLine) {
		++_pc;
		opLine();
	}

	if (peekByte() != kStatementEnter)
		stop(kIcpErrorNoFunction);
}

/** @return false when the expression doesn't continue, because another script starts */
bool IcpScript::finishBuiltinCall() {
	const uint16 call = _context.callStackTop;
	_context.callStackTop += kCallFrameSize;

	const uint16 args = readCode16(call + 2);
	const uint argsSize = _sp - args;
	_sp = args;

	return callBuiltin(readCode16(call) & 0xFF, args, argsSize);
}

bool IcpScript::callBuiltin(byte number, uint16 args, uint argsSize) {
	if (number >= kBuiltinCount) {
		stop(kIcpErrorSyntax);
		return false;
	}

	switch (number) {
	case kBuiltinCallScript:
		// The first argument is the file, which is always 0 for the ICP volume
		_engine->scriptCalled(readData16(kDataSegment, args + 4));
		callScript(readData16(kDataSegment, args + 4), readData16(kDataSegment, args + 8));
		return false;
	case kBuiltinChainScript:
		chainScript(readData16(kDataSegment, args + 4), readData16(kDataSegment, args + 8));
		return false;
	case kBuiltinCallHost:
		callHost(args, argsSize);
		return true;
	case kBuiltinRandom:
	case kBuiltinStrcpy:
	case kBuiltinStrcat:
	case kBuiltinStrlen:
	case kBuiltinStrcmp:
	case kBuiltinStrchr:
	case kBuiltinMemcpy:
	case kBuiltinMemset:
		callLibrary(number, args);
		return true;
	default:
		// TODO: Call the other builtin functions
		debug(1, "TODO: builtin function %02X, with %u arguments", number, argsSize / 4);
		stop(kIcpErrorNone);
		return false;
	}
}

/**
 * Get the next number of the random generator of the scripts.
 *
 * As in the original, it isn't the generator of the engine, and its first seed is always 0:
 * the first new game always starts with the same statistics.
 */
uint16 IcpScript::nextRandom() {
	const byte low = _randomSeed & 0xFF;
	const byte high = _randomSeed >> 8;

	const byte sum = low * 4 + high;
	const uint16 value = ((sum << 8) | low) * 4 + low;
	const byte newLow = (value & 0xFF) + 0x19;
	const byte newHigh = (value >> 8) + high + 0x36;

	_randomSeed = (newHigh << 8) | newLow;
	return _randomSeed;
}

/**
 * Call a function of the C library. The pointers are far pointers.
 *
 * Unlike in C, the functions that write give a pointer to the end of what they wrote.
 */
void IcpScript::callLibrary(byte number, uint16 args) {
	const uint16 first = readData16(kDataSegment, args);
	const uint16 segment = readData16(kDataSegment, args + 2);
	const uint16 second = readData16(kDataSegment, args + 4);
	const uint16 secondSegment = readData16(kDataSegment, args + 6);
	const uint16 count = readData16(kDataSegment, args + 8);

	switch (number) {
	case kBuiltinRandom:
		// From 0 to first - 1
		setWordResult(((uint32)nextRandom() * first) >> 16);
		break;
	case kBuiltinStrcpy:
	case kBuiltinStrcat: {
		uint16 dst = first;
		if (number == kBuiltinStrcat)
			dst += stringLength(segment, first);

		uint16 src = second;
		byte c;
		while ((c = readData8(secondSegment, src++)) != 0)
			writeData8(segment, dst++, c);
		writeData8(segment, dst, 0);
		setPointerResult(segment, dst);
		break;
	}
	case kBuiltinStrlen:
		setWordResult(stringLength(segment, first));
		break;
	case kBuiltinStrcmp: {
		uint16 left = first;
		uint16 right = second;
		while (readData8(segment, left) && readData8(segment, left) == readData8(secondSegment, right)) {
			++left;
			++right;
		}

		// The sign is the opposite of the one in C
		const byte a = readData8(segment, left);
		const byte b = readData8(secondSegment, right);
		setWordResult(a == b ? 0 : (b < a ? 0xFFFF : 1));
		break;
	}
	case kBuiltinStrchr: {
		const uint16 length = stringLength(segment, first);
		uint16 pos = 0;
		while (pos < length && readData8(segment, first + pos) != (second & 0xFF))
			++pos;

		// In the original, an empty string gives the address before it
		if (!length)
			setPointerResult(segment, first - 1);
		else if (pos < length)
			setPointerResult(segment, first + pos);
		else
			setPointerResult(0, 0);
		break;
	}
	case kBuiltinMemcpy:
		// From the first byte to the last one, even when the areas overlap
		for (uint i = 0; i < count; ++i)
			writeData8(segment, first + i, readData8(secondSegment, second + i));
		setPointerResult(segment, first + count);
		break;
	case kBuiltinMemset:
		for (uint i = 0; i < count; ++i)
			writeData8(segment, first + i, second & 0xFF);
		setPointerResult(segment, first + count);
		break;
	default:
		break;
	}
}

uint16 IcpScript::stringLength(uint16 segment, uint16 offset) const {
	uint16 length = 0;
	while (readData8(segment, offset + length))
		++length;

	return length;
}

// Call a function of the engine. The first argument is its number
void IcpScript::callHost(uint16 args, uint argsSize) {
	const uint16 function = readData16(kDataSegment, args);

	// The arguments have 32 bits on the stack, but only the low words are given
	Common::Array<uint16> hostArgs;
	for (uint i = 4; i < argsSize; i += 4)
		hostArgs.push_back(readData16(kDataSegment, args + i));

	uint16 result;
	if (!_engine->callHostFunction(function, hostArgs, result)) {
		debug(1, "TODO: host function %02X, with %u arguments", function, hostArgs.size());
		stop(kIcpErrorNone);
		return;
	}

	setWordResult(result);

	if (_engine->shouldQuit())
		stop(kIcpErrorNone);
}

// Apply the operators on the stack that go before the next one
void IcpScript::reduceByPrecedence(byte nextToken) {
	const byte next = nextToken - 0x80 < ARRAYSIZE(kPriorities) ? kPriorities[nextToken - 0x80] : 0;

	while (_running) {
		const byte token = _data[_sp - 1];
		const byte current = (token >= 0x80 && token - 0x80 < ARRAYSIZE(kPriorities)) ? kPriorities[token - 0x80] : 0;
		if (current == 0 || (current & kPriorityPrefix))
			return;

		if ((current & kPriorityLevel) > (next & kPriorityLevel))
			return;
		if ((current & kPriorityLevel) == (next & kPriorityLevel) && (current & kPriorityRightToLeft))
			return;

		--_sp;
		applyOperator(token);
	}
}

// Apply the operators on the stack, back to the given token
void IcpScript::reduceUntil(byte token) {
	while (_running) {
		const byte current = _data[--_sp];
		if (current == token)
			return;

		applyOperator(current);
	}
}

void IcpScript::applyOperator(byte token) {
	Value left = popValue();

	if (token < kTokenAssign) {
		applyBinary(token - kTokenMul, left);
	} else if (token == kTokenAssign) {
		storeValue(left);
	} else if (token < kTokenLess) {
		applyBinary(token - kTokenMulAssign, left);
		if (_running)
			storeValue(left);
	} else if (token < kTokenLogicalAnd) {
		applyCompare(token - kTokenLess, left);
	} else {
		applyLogical(token, left);
	}
}

void IcpScript::applyBinary(uint index, Value &left) {
	if (index >= kBinaryCount) {
		stop(kIcpErrorSyntax);
		return;
	}

	switch (index) {
	case 0:
		opMul(left);
		break;
	case 1:
		opDivMod(left, false);
		break;
	case 2:
		opDivMod(left, true);
		break;
	case 3:
		opAdd(left);
		break;
	case 4:
		opSub(left);
		break;
	case 5:
		opShl(left);
		break;
	case 6:
		opShr(left);
		break;
	case 7:
		opRol(left);
		break;
	case 8:
		opRor(left);
		break;
	case 9:
		_value.setLong(left.getLong() & _value.getLong());
		break;
	case 10:
		_value.setLong(left.getLong() ^ _value.getLong());
		break;
	default:
		_value.setLong(left.getLong() | _value.getLong());
		break;
	}

	writeStackValue(left);
}

void IcpScript::applyCompare(uint index, const Value &left) {
	const byte flags = left.flags | _value.flags;
	int order;

	if (flags & kValueNear) {
		// For the pointers, only the offsets are compared
		order = (int)left.low - (int)_value.low;
	} else if (flags & kValueSigned) {
		const int32 a = (int32)left.getLong();
		const int32 b = (int32)_value.getLong();
		order = (a > b) - (a < b);
	} else {
		const uint32 a = left.getLong();
		const uint32 b = _value.getLong();
		order = (a > b) - (a < b);
	}

	switch (index) {
	case 0:
		setBoolResult(order < 0);
		break;
	case 1:
		setBoolResult(order <= 0);
		break;
	case 2:
		setBoolResult(order > 0);
		break;
	case 3:
		setBoolResult(order >= 0);
		break;
	case 4:
		setBoolResult(order == 0);
		break;
	default:
		setBoolResult(order != 0);
		break;
	}
}

// Both operands are always evaluated
void IcpScript::applyLogical(byte token, const Value &left) {
	const bool a = testValue(left);
	const bool b = testValue(_value);

	if (token == kTokenLogicalOr)
		setBoolResult(a || b);
	else if (token == kTokenLogicalAnd)
		setBoolResult(a && b);
	else
		setBoolResult(a != b);
}

uint IcpScript::getPointerShift(byte flags, byte elementSize) {
	// The elements of the arrays are near pointers here
	return (flags & (kValuePointerArray | kValueArray)) ? 1 : (elementSize >> 1) & 0x1F;
}

void IcpScript::opAdd(Value &left) {
	const bool leftPointer = left.flags & kValueNear;
	const bool rightPointer = _value.flags & kValueNear;

	if (rightPointer && !leftPointer) {
		_value.low += (uint32)left.low << getPointerShift(_value.flags, _value.elementSize);
		return;
	}

	if (!leftPointer)
		left.setLong(left.getLong() + _value.getLong());
	else if (!rightPointer)
		left.low += (uint32)_value.low << getPointerShift(left.flags, left.elementSize);
	else
		left.low += _value.low;

	_value = left;
}

void IcpScript::opSub(Value &left) {
	const bool leftPointer = left.flags & kValueNear;
	const bool rightPointer = _value.flags & kValueNear;

	if (leftPointer && rightPointer) {
		// Number of elements between the pointers
		const int16 difference = left.low - _value.low;
		const uint shift = getPointerShift(left.flags | _value.flags, left.elementSize);
		_value = left;
		setIntResult(difference >> shift);
		return;
	}

	if (leftPointer)
		left.low -= (uint32)_value.low << getPointerShift(left.flags, left.elementSize);
	else if (rightPointer)
		left.setLong(left.getLong() - _value.low);
	else
		left.setLong(left.getLong() - _value.getLong());

	_value = left;
}

void IcpScript::opMul(Value &left) {
	const bool negative = absOperands(left);
	const uint32 result = left.getLong() * _value.getLong();
	_value.setLong(negative ? 0 - result : result);
}

// The divisor and the results only have 16 bits
void IcpScript::opDivMod(Value &left, bool modulo) {
	const bool negative = absOperands(left);
	const uint32 dividend = left.getLong();
	const uint16 divisor = _value.low;

	// When the quotient is too big, or for a division by 0
	uint16 quotient = 0xFFFF;
	uint16 remainder = 0;
	if (left.high < divisor) {
		quotient = dividend / divisor;
		remainder = dividend % divisor;
	}

	uint32 result = modulo ? remainder : quotient;
	if ((_value.flags & kValueSigned) && (result & 0x8000))
		result |= 0xFFFF0000;

	_value.setLong(negative ? 0 - result : result);
}

void IcpScript::opShl(const Value &left) {
	const uint count = getShiftCount();
	_value.setLong(count < 32 ? left.getLong() << count : 0);
}

void IcpScript::opShr(const Value &left) {
	const uint count = getShiftCount();
	const uint32 value = left.getLong();
	const bool fill = (left.flags & kValueSigned) && (value & 0x80000000);

	uint32 result = count < 32 ? value >> count : 0;
	if (fill && count > 0)
		result |= 0xFFFFFFFF << (32 - count);

	_value.setLong(result);
}

void IcpScript::opRol(const Value &left) {
	uint count = _value.low & 0x1F;
	// As in the original, the result is then the right operand
	if (count == 0)
		return;

	uint32 result = left.getLong();
	if (left.size > 2) {
		result = (result << count) | (result >> (32 - count));
	} else if (left.size == 2) {
		count &= 0x0F;
		result = (result & 0xFFFF0000) | (((left.low << count) | (left.low >> (16 - count))) & 0xFFFF);
	} else {
		const byte low = left.low & 0xFF;
		count &= 7;
		result = (result & 0xFFFFFF00) | (((low << count) | (low >> (8 - count))) & 0xFF);
	}

	_value.setLong(result);
}

void IcpScript::opRor(const Value &left) {
	uint count = _value.low & 0x1F;
	// As in the original, the result is then the right operand
	if (count == 0)
		return;

	uint32 result = left.getLong();
	if (left.size > 2) {
		result = (result >> count) | (result << (32 - count));
	} else if (left.size == 2) {
		count &= 0x0F;
		result = (result & 0xFFFF0000) | (((left.low >> count) | (left.low << (16 - count))) & 0xFFFF);
	} else {
		const byte low = left.low & 0xFF;
		count &= 7;
		result = (result & 0xFFFFFF00) | (((low >> count) | (low << (8 - count))) & 0xFF);
	}

	_value.setLong(result);
}

// Assignment. The left operand must be a variable, else nothing is done.
void IcpScript::storeValue(Value &left) {
	if (left.flags & kValueConstant)
		return;

	const uint32 result = _value.getLong();
	left.setLong(result);

	uint size = MIN<uint>(left.size, 4);
	if ((left.flags & kValueNear) && !(left.flags & kValueFar)) {
		left.high = kDataSegment;
		size = 2;
	}

	writeStackValue(left);

	for (uint i = 0; i < size; ++i)
		writeData8(left.segment, left.offset + i, (result >> (8 * i)) & 0xFF);

	_value = readStackValue();
}

// Apply the prefix operators on the stack to the current value, then the postfix ones that follow it
void IcpScript::applyUnary() {
	// The postfix operators change the variable that was read, before the prefix operators
	Value operand = _value;

	while (_data[_sp - 1] >= kTokenDereference && _data[_sp - 1] <= kTokenUnaryPlus)
		applyPrefix(_data[--_sp]);

	while (peekByte() == kTokenIncrement || peekByte() == kTokenDecrement)
		increment(operand, fetchByte() == kTokenIncrement ? 1 : -1);
}

void IcpScript::applyPrefix(byte token) {
	switch (token) {
	case kTokenDereference:
		opDereference();
		break;
	case kTokenAddressOf:
		opAddressOf();
		break;
	case kTokenNegate:
		_value.setLong(0 - _value.getLong());
		opUnaryPlus();
		break;
	case kTokenNot:
		_value.setLong(~_value.getLong());
		_value.flags |= kValueTemporary;
		break;
	case kTokenLogicalNot:
		_value.setLong(testValue(_value) ? 0 : 1);
		_value.flags |= kValueTemporary;
		break;
	case kTokenIncrement:
		increment(_value, 1);
		break;
	case kTokenDecrement:
		increment(_value, -1);
		break;
	case kTokenCast:
		opCast();
		break;
	default:
		opUnaryPlus();
		break;
	}
}

void IcpScript::opDereference() {
	const byte flags = _value.flags;

	if (flags & kValuePointerArray) {
		// The element of the array is a near pointer
		const uint16 address = _value.low;
		_value.offset = address;
		_value.segment = _value.high;
		_value.flags = (flags & ~(kValuePointerArray | kValueTemporary | kValueFar)) | kValueNear;
		_value.low = readData16(kDataSegment, address);
		_value.high = kDataSegment;
		return;
	}

	// The original has a setting for the size read when this isn't a pointer, but it is always 1
	_value.size = (flags & kValueNear) ? _value.elementSize : 1;
	_value.offset = _value.low;
	_value.segment = (flags & kValueFar) ? _value.high : (uint16)kDataSegment;
	_value.flags = (flags & ~(kValueTemporary | kValueNear | kValueFar)) | kValueLoaded;

	_value.low = readData16(_value.segment, _value.offset);
	_value.high = readData16(_value.segment, _value.offset + 2);
	normalizeValue(_value);
}

void IcpScript::opAddressOf() {
	if (_value.flags & kValueTemporary)
		return;

	_value.low = _value.offset;
	_value.high = _value.segment;
	_value.flags = (_value.flags & ~kValueLoaded) | kValueTemporary | kValueNear;
	_value.elementSize = _value.size;
}

void IcpScript::opUnaryPlus() {
	if (_value.flags & kValueImmediate)
		_value.flags |= kValueSigned;

	_value.flags |= kValueTemporary;
}

void IcpScript::opCast() {
	// The type was pushed before the operator
	const byte type = _data[--_sp];

	_value.size = kTypeSizes[type & 0x1F];
	_value.elementSize = kTypeSizes[type & 7];
	_value.flags = getTypeFlags(type) | (_value.flags & kValueTemporary);
	if (!(type & 1))
		_value.flags |= kValueSigned;

	normalizeValue(_value);
}

// Add 1 or -1 to a variable and load its new value. For a constant, only the value changes.
void IcpScript::increment(Value &value, int16 delta) {
	if (value.flags & kValueImmediate) {
		value.setLong(value.getLong() + (int32)delta);
		return;
	}

	const uint16 low = readData16(value.segment, value.offset);

	if (value.flags & (kValuePointerArray | kValueArray | kValueNear)) {
		writeData16(value.segment, value.offset, low + delta * (1U << getPointerShift(value.flags, value.elementSize)));
	} else if (value.size == 2) {
		writeData16(value.segment, value.offset, low + delta);
	} else if (value.size < 2) {
		writeData8(value.segment, value.offset, (low + delta) & 0xFF);
	} else {
		const uint32 result = (low | ((uint32)readData16(value.segment, value.offset + 2) << 16)) + (int32)delta;
		writeData16(value.segment, value.offset, result & 0xFFFF);
		writeData16(value.segment, value.offset + 2, result >> 16);
	}

	loadValue(value);
}

// Array element: the current value is the index
void IcpScript::applyIndex() {
	const uint16 index = _value.low;
	_value = popValue();

	if (_value.flags & kValueArray) {
		_value.offset += index << 1;
		_value.flags &= ~kValueArray;
		writeStackValue(_value);
		loadValue(_value);
	} else if (_value.flags & (kValuePointerArray | kValueNear)) {
		_value.low += (uint32)index << getPointerShift(_value.flags, _value.elementSize);
		writeStackValue(_value);
		opDereference();
	} else {
		_value.offset += (uint32)index << ((_value.size >> 1) & 0x1F);
		writeStackValue(_value);
		loadValue(_value);
	}
}

uint IcpScript::getShiftCount() const {
	return MIN<uint32>(_value.getLong(), 32);
}

// Prepare a multiplication or a division, which are signed if any of the operands
// is. Returns true if the result has to be negated.
bool IcpScript::absOperands(Value &left) {
	_value.flags |= left.flags & kValueSigned;
	if (!(_value.flags & kValueSigned))
		return false;

	const bool negative = (left.high ^ _value.high) & 0x8000;
	if (_value.high & 0x8000)
		_value.setLong(0 - _value.getLong());
	if (left.high & 0x8000)
		left.setLong(0 - left.getLong());

	return negative;
}

void IcpScript::setBoolResult(bool result) {
	_value.setLong(result ? 1 : 0);
	_value.flags = kValueConstant;
}

void IcpScript::pushOperand(byte token) {
	typeFromToken(token);

	if (token > 0x67) {
		stop(kIcpErrorBadOperand);
		return;
	}

	if (token >= 0x60) {
		// Constant
		_value.offset = 0;
		_value.segment = 0;
		_value.low = readCode16(_pc);
		_value.high = readCode16(_pc + 2);
		normalizeValue(_value);
		_pc += _value.size;
		return;
	}

	uint16 offset = fetchUint16();
	if (token >= 0x40) {
		offset += kCommonStart;
	} else if (token >= 0x20) {
		offset += _context.staticStart;
	} else {
		// Local variable, or argument when it is negative
		if (offset & 0x8000)
			offset += _context.frameArgs;
		offset += _context.frame;
	}

	_value.offset = offset;
	_value.segment = kDataSegment;
	loadValue(_value);
}

/** Flags of a type, without the sign. */
byte IcpScript::getTypeFlags(byte token) {
	const byte type = token & 0x1F;

	if (token >= 0x60)
		return kValueConstant;
	if (type < 8)
		return kValueLoaded;
	if (type < 16)
		return kValueNear;
	if (type < 24)
		return kValueNear | kValueFar;

	return kValueNear | ((type & 1) ? kValueArray : kValuePointerArray);
}

void IcpScript::typeFromToken(byte token) {
	const byte type = token & 0x1F;

	_value.size = kTypeSizes[type];
	_value.elementSize = kTypeSizes[type & 7];

	_value.flags = getTypeFlags(token);

	// The even types are signed, but for the arrays
	if (!(_value.flags & (kValueArray | kValuePointerArray)) && !(token & 1))
		_value.flags |= kValueSigned;
}

void IcpScript::loadValue(Value &value) const {
	if (value.flags & kValueConstant)
		return;

	value.low = readData16(value.segment, value.offset);
	value.high = readData16(value.segment, value.offset + 2);
	normalizeValue(value);
}

// Extend the value to 32 bits
void IcpScript::normalizeValue(Value &value) const {
	if (value.flags & kValueFar)
		return;

	if (value.flags & kValueNear) {
		value.high = kDataSegment;
		return;
	}

	if (value.size > 2)
		return;

	if (value.size == 2)
		value.high = ((value.flags & kValueSigned) && (value.low & 0x8000)) ? 0xFFFF : 0;
	else if (value.flags & kValueSigned) {
		value.low = (int8)(value.low & 0xFF);
		value.high = (value.low & 0x8000) ? 0xFFFF : 0;
	} else {
		value.low &= 0xFF;
		value.high = 0;
	}
}

bool IcpScript::testValue(const Value &value) const {
	// Only the offset counts for a near pointer
	const byte pointer = value.flags & (kValueNear | kValueFar);
	if (pointer == kValueNear || pointer == kValueFar)
		return value.low != 0;

	return (value.low | value.high) != 0;
}

void IcpScript::pushByte(byte value) {
	// The original doesn't check this
	if (_sp >= kDataEnd)
		error("IcpScript::pushByte: Stack overflow");

	_data[_sp++] = value;
}

void IcpScript::pushUint16(uint16 value) {
	pushByte(value & 0xFF);
	pushByte(value >> 8);
}

void IcpScript::pushValue() {
	pushUint16(_value.low);
	pushUint16(_value.high);
	pushUint16(_value.offset);
	pushUint16(_value.segment);
	pushByte(_value.size);
	pushByte(_value.elementSize);
	pushByte(_value.flags);
	pushByte(_value.op);
}

IcpScript::Value IcpScript::popValue() {
	// The original doesn't check this
	if (_sp < _context.staticStart + kValueSize)
		error("IcpScript::popValue: Stack underflow");

	_sp -= kValueSize;
	return readStackValue();
}

IcpScript::Value IcpScript::readStackValue() const {
	const byte *data = _data + _sp;

	Value value;
	value.low = READ_LE_UINT16(data);
	value.high = READ_LE_UINT16(data + 2);
	value.offset = READ_LE_UINT16(data + 4);
	value.segment = READ_LE_UINT16(data + 6);
	value.size = data[8];
	value.elementSize = data[9];
	value.flags = data[10];
	value.op = data[11];
	return value;
}

// The original changes the left operand where it was on the stack. What is left there
// can be read later, by a local variable that isn't initialized.
void IcpScript::writeStackValue(const Value &value) {
	byte *data = _data + _sp;

	WRITE_LE_UINT16(data, value.low);
	WRITE_LE_UINT16(data + 2, value.high);
	WRITE_LE_UINT16(data + 4, value.offset);
	WRITE_LE_UINT16(data + 6, value.segment);
	data[8] = value.size;
	data[9] = value.elementSize;
	data[10] = value.flags;
	data[11] = value.op;
}

/** The segment is the one of the near pointers, or a block given by farAlloc(). */
const byte &IcpScript::getData(uint16 segment, uint16 offset) const {
	if (segment == kDataSegment)
		return _data[offset];

	const Common::Array<byte> *block = _engine->getFarBlock(segment);
	if (!block || offset >= block->size())
		error("IcpScript::getData: Invalid address %04X:%04X", segment, offset);

	return (*block)[offset];
}

byte IcpScript::readData8(uint16 segment, uint16 offset) const {
	return getData(segment, offset);
}

uint16 IcpScript::readData16(uint16 segment, uint16 offset) const {
	return readData8(segment, offset) | (readData8(segment, offset + 1) << 8);
}

void IcpScript::writeData8(uint16 segment, uint16 offset, byte value) {
	const_cast<byte &>(getData(segment, offset)) = value;
}

void IcpScript::writeData16(uint16 segment, uint16 offset, uint16 value) {
	writeData8(segment, offset, value & 0xFF);
	writeData8(segment, offset + 1, value >> 8);
}

byte IcpScript::peekByte() const {
	if (_pc >= kCodeBufferSize)
		error("IcpScript::peekByte: Out of the code buffer");

	return _code[_pc];
}

byte IcpScript::fetchByte() {
	const byte value = peekByte();
	++_pc;
	return value;
}

uint16 IcpScript::fetchUint16() {
	const uint16 value = readCode16(_pc);
	_pc += 2;
	return value;
}

uint16 IcpScript::readCode16(uint16 offset) const {
	if (offset > kCodeBufferSize - 2)
		error("IcpScript::readCode16: Out of the code buffer");

	return READ_LE_UINT16(_code + offset);
}

} // End of namespace Xentar
