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

#include "common/str.h"
#include "common/textconsole.h"
#include "common/util.h"

#include "xentar/format.h"
#include "xentar/icpscript.h"

namespace Xentar {

uint16 TextFormatter::format(uint16 dest, uint16 format) {
	_dest = dest;
	_text = nullptr;
	formatText(format);

	_script.setByte(_dest, 0);
	return _count;
}

Common::String TextFormatter::toString(uint16 format) {
	Common::String text;
	_text = &text;
	formatText(format);

	return text;
}

void TextFormatter::formatText(uint16 format) {
	_count = 0;

	while (byte c = _script.getByte(format++)) {
		if (c == '%')
			format = parseSpec(format);
		else
			putChar(c);
	}
}

uint16 TextFormatter::nextArg() {
	// The original reads whatever follows on the stack
	if (_nextArg >= _args.size()) {
		warning("TextFormatter::nextArg: Missing argument");
		return 0;
	}

	return _args[_nextArg++];
}

uint16 TextFormatter::parseNumber(uint16 &format) {
	uint16 number = 0;
	for (byte c = _script.getByte(format); c >= '0' && c <= '9'; c = _script.getByte(++format))
		number = number * 10 + c - '0';

	return number;
}

uint16 TextFormatter::parseSpec(uint16 format) {
	_pad = ' ';
	_width = 0;
	_flags = 0;

	byte c;
	for (;;) {
		c = _script.getByte(format++);
		if (c == '-')
			_flags |= kFormatLeft;
		else if (c == '+' || c == ' ')	// the original also shows a '+' for the space
			_flags |= kFormatPlus | kFormatLeft;
		else if (c == '#')
			_flags |= kFormatPrefix;
		else if (c == ',')
			_flags |= kFormatThousands;
		else
			break;
	}

	if (c == '0') {
		_pad = '0';
		c = _script.getByte(format++);
	}

	if (c == '*') {
		_width = nextArg();
		c = _script.getByte(format++);
	} else if (c >= '1' && c <= '9') {
		--format;
		_width = parseNumber(format);
		c = _script.getByte(format++);
	}

	// The precision is only used as another width
	if (c == '.') {
		uint16 precision;
		if (_script.getByte(format) == '*') {
			++format;
			precision = nextArg();
		} else {
			precision = parseNumber(format);
		}
		_width = MAX(_width, precision);
		c = _script.getByte(format++);
	}

	_isLong = false;
	for (; c == 'h' || c == 'l'; c = _script.getByte(format++))
		_isLong = c == 'l';

	_type = c;
	switch (c) {
	case 0:
		return format - 1;
	case 'c':
		putCharArg(nextArg());
		break;
	case 's':
		putStringArg(nextArg());
		break;
	case 'x':
	case 'X':
	case 'd':
	case 'i':
	case 'u': {
		uint32 value = nextArg();
		if (_isLong)
			value |= nextArg() << 16;
		else if (c == 'd' || c == 'i')
			value = (int16)value;

		if (c == 'x' || c == 'X')
			putHexadecimal(value);
		else
			putDecimal(value, c != 'u');
		break;
	}
	case '<':
	case 'F':
	case 'N':
	case 'p':
	case 'n':
	case 'r':
	case 'k':
	case 'K':
		// Full-width characters, far pointers, repeated characters, keys... No script uses them
		error("TextFormatter::parseSpec: Format %c isn't supported", c);
		break;
	default:
		putChar(c);
		break;
	}

	return format;
}

void TextFormatter::putChar(byte c) {
	if (c == '\n')
		putRaw('\r');
	putRaw(c);
}

void TextFormatter::putRaw(byte c) {
	if (_text)
		*_text += (char)c;
	else
		_script.setByte(_dest++, c);
	++_count;
}

void TextFormatter::putRepeat(byte c, uint count) {
	while (count--)
		putChar(c);
}

// One character, or two when the high byte isn't 0
void TextFormatter::putCharArg(uint16 value) {
	const uint size = (value >> 8) ? 2 : 1;
	const uint padding = _width > size ? _width - size : 0;

	if (!(_flags & kFormatLeft))
		putRepeat(' ', padding);
	if (size == 2)
		putChar(value >> 8);
	putChar(value & 0xFF);
	if (_flags & kFormatLeft)
		putRepeat(' ', padding);
}

void TextFormatter::putStringArg(uint16 offset) {
	const Common::String text = _script.getString(offset);

	_pad = ' ';
	putPadded(text.c_str(), text.size());
}

void TextFormatter::putHexadecimal(uint32 value) {
	Common::String digits = Common::String::format(_isLong ? "%08X" : "%04X", value);
	if (_type == 'x')
		digits.toLowercase();

	// The leading zeros are only removed without a width
	if (!_width) {
		while (digits.size() > 1 && digits[0] == '0')
			digits.deleteChar(0);
	}

	if (_flags & kFormatPrefix)
		digits = "0x" + digits;

	putPadded(digits.c_str(), digits.size());
}

void TextFormatter::putDecimal(uint32 value, bool isSigned) {
	const uint kStart = 1, kEnd = 11;
	char digits[kEnd + 1];

	const bool isNegative = isSigned && (value & 0x80000000);
	if (isNegative)
		value = 0 - value;

	for (uint i = kEnd - 1; i >= kStart; --i) {
		digits[i] = '0' + value % 10;
		value /= 10;
	}
	digits[0] = _pad;
	digits[kEnd] = 0;

	uint first = kStart;
	while (first < kEnd - 1 && digits[first] == '0')
		digits[first++] = _pad;

	// The width is only used here to pad with zeros
	const uint width = _pad == ' ' ? 0 : MIN<uint>(_width, kEnd);
	uint start = width ? kEnd - width : first;

	if (isNegative || (_flags & kFormatPlus)) {
		const char sign = isNegative ? '-' : '+';
		// As in the original, the sign is lost when there is no room for it
		if (!width)
			digits[--start] = sign;
		else if (start < first)
			digits[start] = sign;
	}

	Common::String text(digits + start);
	if (_flags & kFormatThousands) {
		const uint signSize = Common::isDigit(text[0]) ? 0 : 1;
		for (uint i = text.size(); i > signSize + 3; ) {
			i -= 3;
			text.insertChar(',', i);
		}
	}

	_pad = ' ';
	putPadded(text.c_str(), text.size());
}

void TextFormatter::putPadded(const char *text, uint size) {
	if (_width && _width < size) {
		if (_type == 's') {
			putTruncated(text, _width);
			return;
		}

		// Only the last digits are kept
		text += size - _width;
		size = _width;
	}

	const uint padding = _width > size ? _width - size : 0;
	if (!(_flags & kFormatLeft))
		putRepeat(_pad, padding);
	for (uint i = 0; i < size; ++i)
		putChar(text[i]);
	if (_flags & kFormatLeft)
		putRepeat(' ', padding);
}

// Don't cut the double-byte characters
void TextFormatter::putTruncated(const char *text, uint size) {
	while (size) {
		const byte c = *text++;
		if ((c >= 0x81 && c < 0xA0) || (c >= 0xE0 && c < 0xF0)) {
			if (--size == 0) {
				putChar(' ');
				return;
			}
			putChar(c);
			putChar(*text++);
		} else {
			putChar(c);
		}
		--size;
	}
}

} // End of namespace Xentar
