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

#include "common/endian.h"

#include "xentar/icpscript.h"

namespace Xentar {

struct ItemData {
	uint16 flags;
	byte stats[4];	///< TODO: find the meaning of each one
	uint16 price;
};

static const ItemData kItems[] = {
	{ 0x0000,   0,   0,  0,   0,    0 }, { 0x0009,   1,  10,  0,  70,    5 },	// 0
	{ 0x0009,   1,  15,  0,  80,   15 }, { 0x0009,   2,  20,  2,  70,   30 },	// 2
	{ 0x0009,   2,  25,  3,  75,   50 }, { 0x0009,   2,  30,  4,  80,   80 },	// 4
	{ 0x0009,   4,  40,  5,  90,  100 }, { 0x0009,   5,  50,  5,  85,  300 },	// 6
	{ 0x0009,   5,  60,  8,  85,  500 }, { 0x0009,   5,  70, 10,  90,  800 },	// 8
	{ 0x0009,   5,  80, 12,  95, 1000 }, { 0x0009,   8,  40,  0,  50, 3000 },	// 10
	{ 0x8009,   3, 100, 25, 100, 3000 }, { 0x0000,   0,   0,  0,   0,    0 },	// 12
	{ 0x0000,   0,   0,  0,   0,    0 }, { 0x0000,   0,   0,  0,   0,    0 },	// 14
	{ 0x0000,   0,   0,  0,   0,    0 }, { 0x0000,   0,   0,  0,   0,    0 },	// 16
	{ 0x0000,   0,   0,  0,   0,    0 }, { 0x0000,   0,   0,  0,   0,    0 },	// 18
	{ 0x000A,   5,  10,  2,  60,   40 }, { 0x000A,   5,  20,  3,  70,   80 },	// 20
	{ 0x000A,   6,  30,  5,  75,  200 }, { 0x000A,   6,  50,  7,  80,  400 },	// 22
	{ 0x000A,   4,  70, 10, 100,  700 }, { 0x000A,   5, 100, 10,  90, 1000 },	// 24
	{ 0x0000,   0,   0,  0,   0,    0 }, { 0x0000,   0,   0,  0,   0,    0 },	// 26
	{ 0x0000,   0,   0,  0,   0,    0 }, { 0x0000,   0,   0,  0,   0,    0 },	// 28
	{ 0x0000,   0,   0,  0,   0,    0 }, { 0x0000,   0,   0,  0,   0,    0 },	// 30
	{ 0x0001,   0,   5,  0,  30,    3 }, { 0x0002,   1,  10,  0,  20,    5 },	// 32
	{ 0x0003,   2,  15,  2,  10,   10 }, { 0x0003,   2,  20,  2,  10,   30 },	// 34
	{ 0x0003,   3,  25,  5,  10,  200 }, { 0x0003,   3,  30,  5,  10,  300 },	// 36
	{ 0x0003,   4,  35,  7,   5,  500 }, { 0x0003,   4,  40,  7,  10,  700 },	// 38
	{ 0x0003,   4,  45,  7,  10,  900 }, { 0x0001,   8,  25,  0,   0,  500 },	// 40
	{ 0x8001,   3,  70, 25,  30, 5000 }, { 0x0002,   5,  55, 15,  15, 1200 },	// 42
	{ 0x0001,  10,  60, 15,   5, 3000 }, { 0x0003,   5,  60, 20,  25, 5000 },	// 44
	{ 0x0000,   0,   0,  0,   0,    0 }, { 0x0000,   0,   0,  0,   0,    0 },	// 46
	{ 0x0000,   0,   0,  0,   0,    0 }, { 0x0000,   0,   0,  0,   0,    0 },	// 48
	{ 0x0000,   0,   0,  0,   0,    0 }, { 0x0000,   0,   0,  0,   0,    0 },	// 50
	{ 0x0004,   0,  30, 10,  50,   30 }, { 0x0004,   0,  50, 20,  50,   80 },	// 52
	{ 0x0004,   1,  70, 30,  80,  200 }, { 0x0004,   1,  80, 40,  60,  350 },	// 54
	{ 0x0004,   2, 100, 50,  70,  750 }, { 0x0000,   0,   0,  0,   0,    0 },	// 56
	{ 0x0000,   0,   0,  0,   0,    0 }, { 0x0000,   0,   0,  0,   0,    0 },	// 58
	{ 0x0000,   0,   0,  0,   0,    0 }, { 0x0000,   0,   0,  0,   0,    0 },	// 60
	{ 0x0000,   0,   0,  0,   0,    0 }, { 0x0000,   0,   0,  0,   0,    0 },	// 62
	{ 0x0001,   1,   5,  0,   5,   10 }, { 0x0001,   1,  10,  0,   5,   30 },	// 64
	{ 0x0001,   2,  20,  1,   5,   50 }, { 0x0001,   2,  30,  1,   5,  120 },	// 66
	{ 0x0001,   3,  40,  3,   0,  250 }, { 0x0003,   2,  45, 15,  15, 5000 },	// 68
	{ 0x0000,   0,   0,  0,   0,    0 }, { 0x0000,   0,   0,  0,   0,    0 },	// 70
	{ 0x0002,   1,   5,  0,   0,   20 }, { 0x0002,   1,  10,  0,   0,   40 },	// 72
	{ 0x0002,   2,  20,  0,   5,  100 }, { 0x0002,   2,  30,  3,  15,  200 },	// 74
	{ 0x0002,   2,  40,  5,  10,  350 }, { 0x0000,   0,   0,  0,   0,    0 },	// 76
	{ 0x0000,   0,   0,  0,   0,    0 }, { 0x0000,   0,   0,  0,   0,    0 },	// 78
	{ 0x0003,   1,   5,  0,  20,   10 }, { 0x0003,   1,  10,  0,  20,   20 },	// 80
	{ 0x0003,   2,  15,  1,  10,   40 }, { 0x0003,   2,  20,  1,  10,   80 },	// 82
	{ 0x0003,   4,  30,  2,   5,  150 }, { 0x0003,   4,  35,  2,   5,  300 },	// 84
	{ 0x0003,   4,  40,  2,   5,  500 }, { 0x0001,   5,  50,  3,   0,  800 },	// 86
	{ 0x0002,   5,  55,  4,   5,  500 }, { 0x0003,   4,  60, 15,  10, 5000 },	// 88
	{ 0x0003,   1,  10, 15,  20,  200 }, { 0x0000,   0,   0,  0,   0,    0 },	// 90
	{ 0x0000,   0,   0,  0,   0,    0 }, { 0x0000,   0,   0,  0,   0,    0 },	// 92
	{ 0x0000,   0,   0,  0,   0,    0 }, { 0x0000,   0,   0,  0,   0,    0 },	// 94
	{ 0x000C,   0,  20,  0,  90,   20 }, { 0x000C,   0,  40,  0,  95,   50 },	// 96
	{ 0x000C,   0,  55,  0,  90,  200 }, { 0x000C,   0,  70,  0,  95,  500 },	// 98
	{ 0x000C,   0,  90,  5, 100, 1000 }, { 0x0000,   0,   0,  0,   0,    0 },	// 100
	{ 0x0000,   0,   0,  0,   0,    0 }, { 0x0000,   0,   0,  0,   0,    0 },	// 102
	{ 0x4000,   0,   0,  0,   0, 5000 }, { 0x4000,   0,   0,  0,   0, 5000 },	// 104
	{ 0x4000,   0,   0,  0,   0, 5000 }, { 0x4000,   0,   0,  0,   0, 5000 },	// 106
	{ 0x0000,   0,   0,  0,   0,    0 }, { 0x0000,   0,   0,  0,   0,    0 },	// 108
	{ 0x0000,   0,   0,  0,   0,    0 }, { 0x0000,   0,   0,  0,   0,    0 },	// 110
	{ 0x00F0,   0,   0,  0,   0,   10 }, { 0x00F0,   0,   0,  0,   0,   20 },	// 112
	{ 0x00F0,   0,   0,  0,   0,   40 }, { 0x00F0,   0,   0,  0,   0,  150 },	// 114
	{ 0x00F0,   0,   0,  0,   0,  400 }, { 0x0010,   0,   0,  0,   0,   20 },	// 116
	{ 0x0040,   0,   0,  0,   0,   25 }, { 0x0040,   0,   0,  0,   0,   15 },	// 118
	{ 0x20E0,   0,   0,  0,   0, 2500 }, { 0x20E0,   0,   0,  0,   0, 5000 },	// 120
	{ 0x20E0,   0,   0,  0,   0, 5000 }, { 0x20E0,   0,   0,  0,   0, 5000 },	// 122
	{ 0x20E0,   0,   0,  0,   0, 5000 }, { 0x0040,   0,   0,  0,   0,   50 },	// 124
	{ 0x0040,   0,   0,  0,   0,   50 }, { 0x0040,   0,   0,  0,   0,   50 } 	// 126
};

static const uint16 kPictureAreas[][4] = {
	{   0,   0, 640, 303 },
	{ 200, 304,  16,  18 },
	{ 224, 304,  72,  18 },
	{ 296, 304,  16,  18 },
	{ 200, 322,  16,  18 },
	{ 224, 322,  72,  18 },
	{ 296, 322,  16,  18 },
	{ 296, 340,  16,  18 }
};

/** Initial value of a common variable */
struct CommonVariable {
	uint16 offset;
	uint16 value;
};

static const CommonVariable kCommonWords[] = {
	{ 0x0000, 0x0101 },
	{ 0x0002, 0x0501 },
	{ 0x0008, 0x0001 },
	{ kCommonLanguage, 'E' },
	{ 0x0018, 0x0003 },
	{ 0x001A, 0x0001 },
	{ kCommonScript, 0xFFFF },
	{ kCommonWalkSpeed, 0x0004 },	// configuration
	{ 0x0800, 0x0050 },
	{ kCommonFightSpeed, 0x0004 },
	{ 0x0804, 0x00C8 },
	{ 0x080E, 0x0101 },
	{ 0x0810, 0x0001 },
	{ 0x1318, 0x0020 },
	{ 0x131A, 0x0040 },
	{ 0x131C, 0x0080 },
	{ kCommonSavedSize, 0x07CC },
	{ 0x1324, 0x07DC },	// size of a saved game
	{ 0x132A, 0xFFFF },
	{ 0x132C, 0xFFFF },
	{ 0x1332, 0xFFFF },
	{ 0x133C, 0x000D },
	{ 0x1348, 0x0020 },
	{ 0x136C, 0xFFFF },
	{ 0x1376, 0x0010 },
	{ 0x1384, 0xFFFF },
	{ 0x1386, 0xFFFF },
	{ 0x1388, 0xFFFF },
	{ kCommonSpeaker, 0x0007 },
	{ kCommonSpeakerSlot, 0x0007 },
	{ 0x138A, 0xFFFF },
	{ 0x138C, 0xFFFF },
	{ 0x138E, 0xFFFF },
	{ kCommonMessageStep, 0x000A },
	{ kCommonAnimInterval, 0x0008 },
	{ kCommonAnimEnabled, 0x0001 },
	{ 0x14AD, 0x0001 },
	{ 0x14BA, 0x9876 }	// checked by the scripts
};

/**
 * Set the initial values of the variables that the scripts share with the engine.
 *
 * Only the ones used by the scripts, or by the engine, are here. They are the same in all the versions,
 * except the pointers.
 */
void IcpScript::initCommonVariables() {
	byte *common = _data + kCommonStart;

	for (uint i = 0; i < ARRAYSIZE(kCommonWords); ++i)
		WRITE_LE_UINT16(common + kCommonWords[i].offset, kCommonWords[i].value);

	for (uint i = 0; i < ARRAYSIZE(kPictureAreas); ++i) {
		for (uint j = 0; j < 4; ++j)
			WRITE_LE_UINT16(common + 0x0DF8 + i * 8 + j * 2, kPictureAreas[i][j]);
	}

	for (uint i = 0; i < ARRAYSIZE(kItems); ++i) {
		byte *item = common + 0x0F18 + i * 8;
		WRITE_LE_UINT16(item, kItems[i].flags);
		memcpy(item + 2, kItems[i].stats, sizeof(kItems[i].stats));
		WRITE_LE_UINT16(item + 6, kItems[i].price);
	}

	// Pointers
	WRITE_LE_UINT16(common + kCommonObjectsEnd, kCommonStart + 0x07BA);
	WRITE_LE_UINT16(common + 0x143C, kSequenceStart);
	WRITE_LE_UINT16(common + 0x1448, kMapStart);
	WRITE_LE_UINT16(common + 0x1456, kDataSegment);
}

void IcpScript::setString(uint16 offset, const Common::String &text) {
	for (uint i = 0; i <= text.size(); ++i)
		setByte(offset + i, text.c_str()[i]);
}

void IcpScript::setCommonVariable(uint16 offset, uint16 value) {
	WRITE_LE_UINT16(_data + kCommonStart + offset, value);
}

} // End of namespace Xentar
