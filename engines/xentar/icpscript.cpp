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

/** Tokens of the expressions. The ones below 0x80 are operands. */
enum {
	kTokenIndex = 0x8C,			///< [
	kTokenDereference = 0xB0,	///< first of the prefix operators
	kTokenIncrement = 0xB5,
	kTokenDecrement = 0xB6,
	kTokenCast = 0xB7,			///< last of the prefix operators, but for the unary plus
	kTokenUnaryPlus = 0xB8,
	kTokenEnd = 0xBC,
	kTokenNextArg = 0xBD,
	kTokenOpen = 0xC0,			///< (
	kTokenCall = 0xC1,
	kTokenClose = 0xC2,			///< )
	kTokenCloseIndex = 0xC3,	///< ]
	kTokenEndCall = 0xC4,
	kTokenCallBuiltin = 0xC5,
	kTokenEndCallBuiltin = 0xC6,
	kTokenCondition = 0xC7,		///< ?
	kTokenElse = 0xC8,			///< :
	kTokenStart = 0xCC			///< only on the stack
};

/** Size of the operands, by type. The first 8 are also the sizes of the elements. */
static const byte kTypeSizes[32] = {
	1, 1, 2, 2, 4, 4, 4, 1,		// char, short and long, signed then unsigned
	2, 2, 2, 2, 2, 2, 2, 2,		// near pointers to the previous types
	4, 4, 4, 4, 4, 4, 4, 4,		// far pointers
	2, 2, 2, 2, 2, 2, 4, 1		// arrays
};

IcpScript::IcpScript(VolumeManager &volumes) : _volumes(volumes), _context(), _pc(0), _sp(0), _value(),
	_result(0), _running(false), _linePending(false), _error(kIcpErrorNone), _errorPos(0) {
	memset(_code, 0, sizeof(_code));
	// TODO: Read the initial values of the common variables in KX.EXE
	memset(_data, 0, sizeof(_data));
}

void IcpScript::resetContext(uint16 arg) {
	_context.arg = arg;
	_context.header = 0;
	_context.callStackStart = kCodeBufferSize;
	_context.callStackTop = kCodeBufferSize;
	_context.codeRoom = kCodeBufferSize - kCodeReserve;
	_context.staticStart = kDataStart;
	_context.dataRoom = kDataBufferSize - kDataReserve;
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
	_running = true;
	_error = kIcpErrorNone;
	mainLoop();

	return _error;
}

void IcpScript::mainLoop() {
	_pc = _context.pc;
	_sp = _context.sp;

	// The argument of the script is pushed as a signed 32-bit value
	WRITE_LE_UINT32(_data + _sp, (int32)(int16)_context.arg);
	_sp += 4;
	_context.frameArgs = 0;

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
		case 0xE5:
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
		case 0xEC:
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

	// TODO: Go back to the calling script, if there is one
	stop(kIcpErrorNone);
}

void IcpScript::setIntResult(int16 result) {
	_value.low = result;
	_value.high = result < 0 ? 0xFFFF : 0;
	_value.flags = kValueConstant | kValueSigned;
}

void IcpScript::opExpression() {
	pushByte(kTokenStart);
	exprLoop(true);
}

void IcpScript::opIf() {
	const uint16 thenTarget = fetchUint16();
	const uint16 elseTarget = fetchUint16();
	_pc = _context.codeStart + (testValue() ? thenTarget : elseTarget);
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
	if (testValue())
		_pc = _context.codeStart + target;
}

void IcpScript::opJumpIfFalse() {
	const uint16 target = fetchUint16();
	if (!testValue())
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
	case kTokenEndCall:
	case kTokenCallBuiltin:
	case kTokenEndCallBuiltin:
		stopTodo("function call");
		return false;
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

	// TODO: Apply the prefix and postfix operators
	const byte pending = _data[_sp - 1];
	if ((pending >= kTokenDereference && pending <= kTokenUnaryPlus) ||
			peekByte() == kTokenIncrement || peekByte() == kTokenDecrement) {
		stopTodo("unary operator");
		return false;
	}

	const byte token = fetchByte();
	switch (token) {
	case kTokenClose:
		reduceUntil(kTokenOpen);
		return true;
	case kTokenCloseIndex:
		stopTodo("array");
		return false;
	case kTokenNextArg:
	case kTokenEndCall:
	case kTokenEndCallBuiltin:
		stopTodo("function call");
		return false;
	case kTokenCondition:
	case kTokenElse:
		stopTodo("conditional expression");
		return false;
	case kTokenEnd:
		reduceUntil(kTokenStart);
		return false;
	default:
		if (token < 0x80 || token > 0xDF) {
			stop(kIcpErrorSyntax);
			return false;
		}

		// TODO: First apply the operators on the stack that have a higher priority
		pushValue();
		pushByte(token);
		operandNext = true;
		return true;
	}
}

// Apply the operators on the stack, back to the given token
void IcpScript::reduceUntil(byte token) {
	--_sp;
	if (_data[_sp] != token)
		stopTodo("binary operator");
}

void IcpScript::stopTodo(const char *feature) {
	debug(1, "TODO: %s at %04X, stopping the script", feature, _context.pc - _context.codeStart);
	stop(kIcpErrorNone);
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
		normalizeValue();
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
	loadValue();
}

void IcpScript::typeFromToken(byte token) {
	const byte type = token & 0x1F;

	_value.size = kTypeSizes[type];
	_value.elementSize = kTypeSizes[type & 7];

	if (token >= 0x60)
		_value.flags = kValueConstant;
	else if (type < 8)
		_value.flags = kValueLoaded;
	else if (type < 16)
		_value.flags = kValueNear;
	else if (type < 24)
		_value.flags = kValueNear | kValueFar;
	else
		_value.flags = kValueNear | ((type & 1) ? kValueArray : kValuePointerArray);

	// The even types are signed
	if (!(_value.flags & (kValueArray | kValuePointerArray)) && !(token & 1))
		_value.flags |= kValueSigned;
}

void IcpScript::loadValue() {
	if (_value.flags & kValueConstant)
		return;

	_value.low = readData16(_value.segment, _value.offset);
	_value.high = readData16(_value.segment, _value.offset + 2);
	normalizeValue();
}

// Extend the value to 32 bits
void IcpScript::normalizeValue() {
	if (_value.flags & kValueFar)
		return;

	if (_value.flags & kValueNear) {
		_value.high = kDataSegment;
		return;
	}

	if (_value.size > 2)
		return;

	if (_value.size == 2)
		_value.high = ((_value.flags & kValueSigned) && (_value.low & 0x8000)) ? 0xFFFF : 0;
	else if (_value.flags & kValueSigned) {
		_value.low = (int8)(_value.low & 0xFF);
		_value.high = (_value.low & 0x8000) ? 0xFFFF : 0;
	} else {
		_value.low &= 0xFF;
		_value.high = 0;
	}
}

bool IcpScript::testValue() const {
	// Only the offset counts for a near pointer
	const byte pointer = _value.flags & (kValueNear | kValueFar);
	if (pointer == kValueNear || pointer == kValueFar)
		return _value.low != 0;

	return (_value.low | _value.high) != 0;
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

uint16 IcpScript::readData16(uint16 segment, uint16 offset) const {
	// TODO: Handle the other segments
	if (segment != kDataSegment)
		error("IcpScript::readData16: Unknown segment %04X", segment);

	return _data[offset] | (_data[(uint16)(offset + 1)] << 8);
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
