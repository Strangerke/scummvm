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

#ifndef XENTAR_TEXT_H
#define XENTAR_TEXT_H

#include "common/array.h"
#include "common/ptr.h"
#include "common/scummsys.h"
#include "common/stream.h"

namespace Xentar {

class VolumeManager;

/**
 * Texts of a script, or of the engine: an entry of the TXE volume.
 *
 * The header is "CX", a version, the number of texts and the positions of two tables:
 * the message number of each text, then its position in the entry.
 */
class TextBank {
public:
	TextBank() : _entry(kNoEntry) {}

	/**
	 * Open the texts of an entry. When it is empty, the previous texts are kept.
	 *
	 * @return false if the entry is empty
	 */
	bool open(const VolumeManager &volumes, uint entry);

	/** Read and decode a message. It has one or more paragraphs, with a 0 after each and one more at the end. */
	void getText(uint message, Common::Array<char> &text);

private:
	enum {
		kNoEntry = 0xFFFF,
		kMaxTexts = 0x1FF,	///< size of the tables of the original
		kMaxTextSize = 0x200
	};

	void readTable(Common::Array<uint16> &table, uint16 offset, uint count);

	uint _entry;
	Common::ScopedPtr<Common::SeekableReadStream> _stream;
	Common::Array<uint16> _messages;
	Common::Array<uint16> _offsets;
};

} // End of namespace Xentar

#endif
