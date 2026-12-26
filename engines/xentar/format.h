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

#ifndef XENTAR_FORMAT_H
#define XENTAR_FORMAT_H

#include "common/array.h"
#include "common/scummsys.h"
#include "common/str.h"

namespace Xentar {

class IcpScript;

/**
 * sprintf() of the original, on the memory of the scripts.
 *
 * It differs from the standard one: a number is cut to its width, the precision
 * is another width, and ',' separates the thousands.
 */
class TextFormatter {
public:
	/**
	 * @param args	16-bit arguments. A long one takes two of them, the low word first
	 * @param firstArg	first argument after the format
	 */
	TextFormatter(IcpScript &script, const Common::Array<uint16> &args, uint firstArg) :
		_script(script), _args(args), _nextArg(firstArg), _dest(0), _text(nullptr), _count(0), _flags(0),
		_pad(' '), _width(0), _isLong(false), _type(0) {}

	/**
	 * Write a formatted text.
	 *
	 * @return the number of characters, without the final 0
	 */
	uint16 format(uint16 dest, uint16 format);
	/** The same, but the text isn't written in the memory of the scripts */
	Common::String toString(uint16 format);

private:
	enum {
		kFormatLeft = 0x01,
		kFormatPrefix = 0x02,		///< 0x before the hexadecimal numbers
		kFormatThousands = 0x08,
		kFormatPlus = 0x40
	};

	void formatText(uint16 format);
	uint16 nextArg();
	uint16 parseNumber(uint16 &format);
	uint16 parseSpec(uint16 format);
	void putChar(byte c);
	void putRaw(byte c);
	void putRepeat(byte c, uint count);
	void putCharArg(uint16 value);
	void putStringArg(uint16 offset);
	void putHexadecimal(uint32 value);
	void putDecimal(uint32 value, bool isSigned);
	void putPadded(const char *text, uint size);
	void putTruncated(const char *text, uint size);

	IcpScript &_script;
	const Common::Array<uint16> &_args;
	uint _nextArg;
	uint16 _dest;
	Common::String *_text;	///< used instead of _dest, unless it's nullptr
	uint16 _count;
	byte _flags;
	char _pad;
	uint16 _width;
	bool _isLong;
	char _type;
};

} // End of namespace Xentar

#endif
