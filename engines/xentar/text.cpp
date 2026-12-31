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
#include "common/textconsole.h"

#include "xentar/text.h"
#include "xentar/vol.h"

namespace Xentar {

/**
 * Open the texts of an entry. When it is empty, the previous texts are kept.
 *
 * @return false if the entry is empty
 */
bool TextBank::open(const VolumeManager &volumes, uint entry) {
	if (entry == _entry)
		return true;

	Common::SeekableReadStream *stream = volumes.load(kVolTxe, entry);
	if (!stream)
		return false;

	_stream.reset(stream);
	_entry = entry;

	_stream->skip(4);	// "CX" and the version, not checked by the original
	const uint16 count = _stream->readUint16LE();
	const uint16 messagesOffset = _stream->readUint16LE();
	const uint16 offsetsOffset = _stream->readUint16LE();

	// The original runs script 0x8D here, which shows an error
	if (count >= kMaxTexts)
		error("TextBank::open: Too many texts in entry %u", entry);

	// The original also reads one more value in both tables
	readTable(_messages, messagesOffset, count);
	readTable(_offsets, offsetsOffset, count);

	debug(2, "Texts of entry %u: %u messages", entry, count);
	return true;
}

/** Read and decode a message. It has one or more paragraphs, with a 0 after each and one more at the end. */
void TextBank::getText(uint message, Common::Array<char> &text) {
	uint index = 0;
	while (index < _messages.size() && _messages[index] != message)
		++index;

	// The original runs script 0x8D here, which shows an error
	if (index == _messages.size())
		error("TextBank::getText: No message %u in entry %u", message, _entry);

	// The array is filled with 0, and two are kept after the text
	text.clear();
	text.resize(kMaxTextSize + 2);
	_stream->seek(_offsets[index]);
	const uint size = _stream->read(text.data(), kMaxTextSize);

	for (uint i = 0; i < size && (text[i] || text[i + 1]); ++i) {
		const byte c = text[i];
		if (c >= 0x20)
			text[i] = (char)(0x1F - c);
	}
}

// Get the numbers of all the messages with the same text, in their order.
void TextBank::getSameMessages(uint message, Common::Array<uint16> &same) const {
	uint index = 0;
	while (index < _messages.size() && _messages[index] != message)
		++index;

	if (index == _messages.size())
		return;

	for (uint i = 0; i < _offsets.size(); ++i) {
		if (_offsets[i] == _offsets[index])
			same.push_back(_messages[i]);
	}
}

void TextBank::readTable(Common::Array<uint16> &table, uint16 offset, uint count) {
	table.resize(count);
	_stream->seek(offset);
	for (uint i = 0; i < count; ++i)
		table[i] = _stream->readUint16LE();

	if (_stream->eos() || _stream->err())
		error("TextBank::readTable: Invalid table in entry %u", _entry);
}

} // End of namespace Xentar
