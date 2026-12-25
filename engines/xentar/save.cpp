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

#include "common/algorithm.h"
#include "common/ptr.h"
#include "common/savefile.h"
#include "common/str-array.h"
#include "common/system.h"

#include "xentar/xentar.h"

namespace Xentar {

/**
 * Entries of the list of saved games, in the memory of the scripts:
 * the name of the file, without its extension, the level and the date.
 */
enum {
	kSaveListSize = 1400,
	kSaveListMax = 99,
	kSaveEntrySize = 14,
	kSaveNameSize = 8,
	kSaveEntryLevel = 9,
	kSaveEntryDate = 10		///< 32 bits, date and time in the DOS format
};

/** Header of a saved game */
enum {
	kSaveHeaderSize = 16,
	kSaveHeaderLevel = 10,
	/** Not used by the original, which takes the date of the file. ScummVM doesn't give it. */
	kSaveHeaderDate = 12
};

static const char *const kSaveExtension = ".REC";

/**
 * List the saved games. They are in the ScummVM saves directory, as
 * target.NAME.REC
 *
 * ICP host function 0x5B
 *
 * @return the number of saved games
 */
uint XentarEngine::saveListFiles() {
	if (_icpScript.getCommonWord(kCommonSaveList) == 0)
		_icpScript.setCommonVariable(kCommonSaveList, _icpScript.nearAlloc(kSaveListSize));

	const uint16 list = _icpScript.getCommonWord(kCommonSaveList);
	const Common::String prefix = _targetName + ".";
	Common::SaveFileManager *saveFiles = _system->getSavefileManager();
	Common::StringArray names = saveFiles->listSavefiles(prefix + "*" + kSaveExtension);
	Common::sort(names.begin(), names.end());

	uint count = 0;
	uint16 entry = list;
	for (uint i = 0; i < names.size() && count < kSaveListMax; ++i) {
		Common::String name(names[i].c_str() + prefix.size(), names[i].size() - prefix.size() - strlen(kSaveExtension));
		// Another target can start with the same name
		if (name.empty() || name.size() > kSaveNameSize || name.contains('.'))
			continue;
		name.toUppercase();

		byte header[kSaveHeaderSize] = { 0 };
		Common::ScopedPtr<Common::InSaveFile> file(saveFiles->openForLoading(names[i]));
		if (file)
			file->read(header, sizeof(header));

		for (uint j = 0; j < kSaveEntrySize; ++j)
			_icpScript.setByte(entry + j, j < name.size() ? name[j] : 0);
		_icpScript.setByte(entry + kSaveEntryLevel, header[kSaveHeaderLevel]);
		_icpScript.setWord(entry + kSaveEntryDate, READ_LE_UINT16(header + kSaveHeaderDate));
		_icpScript.setWord(entry + kSaveEntryDate + 2, READ_LE_UINT16(header + kSaveHeaderDate + 2));

		entry += kSaveEntrySize;
		++count;
	}
	_icpScript.setByte(entry, 0);

	const uint16 order = _icpScript.getCommonWord(kCommonSaveOrder);
	if (order != 0)
		saveSortList(list, count, order - 1);

	return count;
}

/** @return true when the first of the two entries goes before the second one, in ascending order */
bool XentarEngine::saveIsBefore(uint16 entry, bool byDate) const {
	const uint16 next = entry + kSaveEntrySize;

	if (byDate) {
		const uint16 date = _icpScript.getWord(entry + kSaveEntryDate + 2);
		const uint16 nextDate = _icpScript.getWord(next + kSaveEntryDate + 2);
		if (date != nextDate)
			return date < nextDate;
		return _icpScript.getWord(entry + kSaveEntryDate) < _icpScript.getWord(next + kSaveEntryDate);
	}

	for (uint i = 0; i < kSaveNameSize; ++i) {
		if (_icpScript.getByte(entry + i) != _icpScript.getByte(next + i))
			return _icpScript.getByte(entry + i) < _icpScript.getByte(next + i);
	}
	return false;
}

/** Sort by name (0), or by date (2). Adding 1 gives the descending order. */
void XentarEngine::saveSortList(uint16 list, uint count, uint order) {
	const bool descending = (order & 1) != 0;
	const bool byDate = (order & 2) != 0;

	for (uint last = count; last > 1; --last) {
		uint16 entry = list;
		for (uint i = 1; i < last; ++i, entry += kSaveEntrySize) {
			if (saveIsBefore(entry, byDate) != descending)
				continue;

			for (uint j = 0; j < kSaveEntrySize; ++j) {
				const byte value = _icpScript.getByte(entry + j);
				_icpScript.setByte(entry + j, _icpScript.getByte(entry + kSaveEntrySize + j));
				_icpScript.setByte(entry + kSaveEntrySize + j, value);
			}
		}
	}
}

} // End of namespace Xentar
