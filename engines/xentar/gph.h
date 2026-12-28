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


#ifndef XENTAR_GPH_H
#define XENTAR_GPH_H

#include "common/bitstream.h"
#include "common/endian.h"
#include "common/rect.h"

namespace Common {
class SeekableReadStream;
}

namespace Graphics {
struct Surface;
}

namespace Xentar {

enum {
	kPaletteColors = 16,
	/** Two bytes per color: red << 4 | blue, then green */
	kPackedPaletteSize = kPaletteColors * 2
};

/** What to do with the palette of a picture */
enum PaletteMode {
	kPaletteShow = 0,	///< store it as the scene palette, and show it
	kPaletteStore = 1,	///< store it as the scene palette only
	kPaletteIgnore = 2
};

/**
 * Huffman tree stored in front of the data of a picture.
 *
 * The original has one copy of this code for each of the two trees, which only
 * differ by the size of the leaves: 9 bits and 8 bits.
 */
class GphTree {
public:
	/** @param leafBits	size of a leaf, 9 at most */
	GphTree(uint leafBits) : _leafBits(leafBits), _firstNode(1 << leafBits), _nodeCount(0) {}

	/** Read the tree and prepare the lookup tables. */
	void load(Common::BitStream8MSB &bits);

	uint16 decodeSym(Common::BitStream8MSB &bits) const;

private:
	uint16 readTree(Common::BitStream8MSB &bits);
	void buildFastLookup(byte prefix, uint16 root);
	uint16 nextNode(uint16 node, uint bit) const;

	const uint _leafBits;
	/** Values from this one are nodes, the ones below are leaves */
	const uint16 _firstNode;
	uint _nodeCount;
	uint16 _nodes[512][2];
	/** Symbol or node reached with the next 8 bits, and number of bits used */
	uint16 _fastSymbols[256];
	byte _fastLengths[256];
};

/** Unpacks the pictures of the GPH files. */
class GphDecoder {
public:
	/** The scripts use the two palettes too, so they are in their memory. */
	GphDecoder(byte *scenePalette, byte *shownPalette);

	/**
	 * Find a picture, and get its palette. Afterwards the stream is on the
	 * position of the picture, where decode() starts.
	 *
	 * @param index	number of the picture, from 1
	 * @return whether the palette has to be shown
	 */
	bool getImage(uint index, Common::SeekableReadStream &gph, PaletteMode paletteMode);

	/**
	 * Unpack a picture at its own position in the destination.
	 *
	 * @return false when the picture doesn't fit in the screen
	 */
	bool decode(Common::SeekableReadStream &gph, Graphics::Surface &dst);

	/** Position of the last picture. The horizontal values are multiples of 8 */
	const Common::Rect &getRect() const { return _rect; }

	const byte *getScenePalette() const { return _scenePalette; }
	const byte *getShownPalette() const { return _shownPalette; }
	/** Change a color of the shown palette, given as two bytes like in the pictures. */
	void setShownColor(uint index, uint16 color) { WRITE_LE_UINT16(_shownPalette + index * 2, color); }
	/** Note that the scene palette is now on screen. */
	void showScenePalette() { memcpy(_shownPalette, _scenePalette, kPackedPaletteSize); }

private:
	enum {
		kRingSize = 0x1400,
		kMaxHeight = 480,
		/** Width of the screen, in groups of 8 pixels */
		kScreenColumns = 80
	};

	void writePixels(uint count);

	byte *const _scenePalette;	///< last palette stored by a picture
	byte *const _shownPalette;	///< palette to show on screen

	Common::Rect _rect;
	uint16 _distances[256];
	byte _ring[kRingSize];

	// Destination, in groups of 8 pixels horizontally
	Graphics::Surface *_dst;
	uint _dstColumn;
	uint _dstRow;
	uint _columns;
	uint _columnsLeft;
};

} // End of namespace Xentar

#endif
