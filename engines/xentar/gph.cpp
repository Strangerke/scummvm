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
#include "common/stream.h"
#include "common/textconsole.h"
#include "graphics/surface.h"

#include "xentar/gph.h"

namespace Xentar {

void GphTree::load(Common::BitStream8MSB &bits) {
	_nodeCount = 0;
	memset(_nodes, 0, sizeof(_nodes));

	const uint16 root = readTree(bits);
	for (uint prefix = 0; prefix < 256; ++prefix)
		buildFastLookup(prefix, root);
}

uint16 GphTree::readTree(Common::BitStream8MSB &bits) {
	// 1 is a node followed by its two branches, 0 is a leaf
	if (!bits.getBit())
		return bits.getBits(_leafBits);

	const uint node = _nodeCount++;
	if (node >= _firstNode)
		error("GphTree::readTree: Too many nodes");

	_nodes[node][0] = readTree(bits);
	_nodes[node][1] = readTree(bits);
	return node + _firstNode;
}

uint16 GphTree::nextNode(uint16 node, uint bit) const {
	return _nodes[node & (_firstNode - 1)][bit];
}

void GphTree::buildFastLookup(byte prefix, uint16 root) {
	uint16 node = root;
	byte length = 0;
	do {
		node = nextNode(node, (prefix >> (7 - length)) & 1);
		++length;
	} while (node >= _firstNode && length < 8);

	_fastSymbols[prefix] = node;
	_fastLengths[prefix] = length;
}

uint16 GphTree::decodeSym(Common::BitStream8MSB &bits) const {
	const uint prefix = bits.peekBits(8);
	bits.skip(_fastLengths[prefix]);

	uint16 node = _fastSymbols[prefix];
	while (node >= _firstNode)
		node = nextNode(node, bits.getBit());

	return node;
}

GphDecoder::GphDecoder(byte *scenePalette, byte *shownPalette) : _scenePalette(scenePalette), _shownPalette(shownPalette), _dst(nullptr), _dstColumn(0), _dstRow(0), _columns(0), _columnsLeft(0) {
	memset(_distances, 0, sizeof(_distances));
	memset(_ring, 0, sizeof(_ring));
}

bool GphDecoder::getImage(uint index, Common::SeekableReadStream &gph, PaletteMode paletteMode) {
	// The original returns a null pointer for these two errors, but its caller doesn't check it
	if (gph.readUint32BE() != MKTAG('G', 'P', 'H', 0x1D))
		error("GphDecoder::getImage: Not a GPH file");

	const uint count = gph.readUint16LE();
	--index;
	if (index >= count)
		error("GphDecoder::getImage: No picture %u", index + 1);

	gph.skip(index * 4);
	gph.seek(gph.readUint32LE() + 4);

	const uint16 flags = gph.readUint16LE();
	bool shown = false;
	if (!(flags & 4)) {
		if (paletteMode == kPaletteIgnore) {
			gph.skip(kPackedPaletteSize);
		} else {
			gph.read(_scenePalette, kPackedPaletteSize);
			if (paletteMode == kPaletteShow) {
				showScenePalette();
				shown = true;
			}
		}
	}

	// The position is needed even when the picture isn't drawn. decode() reads it again
	const int64 pos = gph.pos();
	const uint x1 = gph.readUint16LE();
	const uint y1 = gph.readUint16LE();
	const int width = gph.readUint16LE() + 1 - x1;
	const int height = MIN<int>(gph.readUint16LE() + 1 - y1, kMaxHeight);
	if (width > 0 && height > 0)
		_rect = Common::Rect(x1 * 2, y1, (x1 + width) * 2, y1 + height);
	gph.seek(pos);

	return shown;
}

// The original can also draw at another position, or unpack in a memory block,
// but the game doesn't use it
bool GphDecoder::decode(Common::SeekableReadStream &gph, Graphics::Surface &dst) {
	// Inclusive coordinates. Horizontally, they are in units of 2 pixels, which is one byte
	const uint x1 = gph.readUint16LE();
	const uint y1 = gph.readUint16LE();
	const int width = gph.readUint16LE() + 1 - x1;
	int height = gph.readUint16LE() + 1 - y1;
	if (width <= 0 || height <= 0)
		return false;

	height = MIN<int>(height, kMaxHeight);
	_rect = Common::Rect(x1 * 2, y1, (x1 + width) * 2, y1 + height);

	_dst = &dst;
	_dstColumn = x1 >> 2;
	_dstRow = y1;
	_columns = _columnsLeft = width >> 2;
	if (_dstColumn + _columns > kScreenColumns || _dstRow + height > kMaxHeight)
		return false;

	debug(3, "Picture of %dx%d at %u, %u", width * 2, height, x1 * 2, y1);

	// The distances are relative to the width, to copy from the previous rows
	for (uint i = 0; i < 256; ++i) {
		if (width <= 16)
			_distances[i] = i + 1;
		else if (i & 8)
			_distances[i] = ((i >> 4) + 1) * width + (i & 15) - 15;
		else
			_distances[i] = (i >> 4) * width + (i & 15) + 1;
	}

	memset(_ring, 0, sizeof(_ring));

	Common::BitStream8MSB bits(gph);
	GphTree symbols(9), distances(8);
	symbols.load(bits);
	distances.load(bits);

	uint pos = 0;
	int length;
	for (int remaining = width * height - 1; remaining >= 0; remaining -= length) {
		const uint16 symbol = symbols.decodeSym(bits);
		if (symbol < 256) {
			_ring[pos++] = symbol;
			if (pos >= kRingSize) {
				writePixels(kRingSize / 4);
				pos = 0;
			}
			length = 1;
		} else {
			length = (symbol & 0xFF) + 3;

			int src = pos - _distances[distances.decodeSym(bits)];
			if (src < 0)
				src += kRingSize;

			for (int i = 0; i < length; ++i) {
				_ring[pos++] = _ring[src++];
				if (src >= kRingSize)
					src = 0;
				if (pos >= kRingSize) {
					writePixels(kRingSize / 4);
					pos = 0;
				}
			}
		}
	}

	if (pos)
		writePixels(pos / 4);

	return true;
}

// The original has one routine for the video memory and one for a buffer. They
// split the pixels in 4 planes, while the surface has one byte per pixel
void GphDecoder::writePixels(uint count) {
	const byte *src = _ring;

	for (; count > 0; --count) {
		// Only the first 400 rows are on the screen
		if (_dstRow < (uint)_dst->h) {
			byte *dst = (byte *)_dst->getBasePtr(_dstColumn * 8, _dstRow);

			// 2 pixels per byte: bits 7, 5, 3 and 1, then bits 6, 4, 2 and 0
			for (int i = 0; i < 4; ++i) {
				for (int shift = 1; shift >= 0; --shift) {
					const byte value = src[i] >> shift;
					*dst++ = ((value >> 3) & 8) | ((value >> 2) & 4) | ((value >> 1) & 2) | (value & 1);
				}
			}
		}

		src += 4;
		++_dstColumn;
		if (--_columnsLeft == 0) {
			_columnsLeft = _columns;
			_dstColumn -= _columns;
			++_dstRow;
		}
	}
}

} // End of namespace Xentar
