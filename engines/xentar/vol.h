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


#ifndef XENTAR_VOL_H
#define XENTAR_VOL_H

#include "common/scummsys.h"

namespace Common {
class SeekableReadStream;
}

namespace Xentar {

/** Volume numbers, in the order of the name table of KX.EXE. The scripts use them too. */
enum VolumeId {
	kVolCel = 0,
	kVolMap = 1,
	kVolSeq = 2,
	kVolChp = 3,
	kVolDat = 4,
	kVolFace = 5,
	kVolOpen = 6,
	kVolEnd = 7,
	kVolEnm = 8,
	kVolEtc = 9,
	kVolEmi = 10,
	kVolIcp = 11,
	kVolTxe = 12,
	kVolAsq = 13,
	kVolPicA = 14,
	kVolPic1 = 15,
	kVolPic2 = 16,
	kVolPic3 = 17,
	kVolPic4 = 18,
	kVolOpenF = 19,
	kVolDemoF = 20,
	kVolPic = 21,
	kVolPicA2 = 22,
	kVolAsq2 = 23,
	kVolKey = 24,
	kVolCount = 25
};

/**
 * Access to the VOL archives.
 *
 * An archive starts with a table of 32-bit offsets, which ends where the first
 * entry starts. Entry i goes from offset[i] to offset[i + 1], and is empty when
 * both are equal. The unused slots at the end of the table are set to 0.
 */
class VolumeManager {
public:
	/** @param isDemo	the volumes are named KD*.VOL instead of KX*.VOL */
	VolumeManager(bool isDemo) : _isDemo(isDemo) {}

	/**
	 * Load an entry of a volume. As in the original, a missing volume or an invalid
	 * entry is a fatal error.
	 *
	 * @param useRatedArt	look for the uncensored volume (KR*.VOL) first
	 * @return the entry, or nullptr when it is empty. To be deleted by the caller.
	 */
	Common::SeekableReadStream *load(uint volume, uint entry, bool useRatedArt = false) const;

	/**
	 * Open a volume at the start of an entry.
	 *
	 * @param size	size of the entry
	 * @param quiet	only look for the uncensored volume, and return nullptr when it is missing
	 * @return the volume, or nullptr when the entry is empty. To be deleted by the caller.
	 */
	Common::SeekableReadStream *openEntry(uint volume, uint entry, bool useRatedArt, uint32 &size, bool quiet = false) const;

private:
	Common::SeekableReadStream *open(uint volume, bool useRatedArt, bool quiet) const;

	bool _isDemo;
};

} // End of namespace Xentar

#endif
