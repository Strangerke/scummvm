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
#include "common/config-manager.h"
#include "common/ptr.h"
#include "common/savefile.h"
#include "common/str-array.h"
#include "common/system.h"
#include "engines/metaengine.h"
#include "graphics/scaler.h"
#include "gui/saveload.h"

#include "xentar/xentar.h"

namespace Xentar {

/**
 * Entries of the list of saved games, in the memory of the scripts:
 * the name of the file, without its extension, the map and the date.
 */
enum {
	kSaveListSize = 1400,
	kSaveListMax = 99,
	kSaveEntrySize = 14,
	kSaveNameSize = 8,
	kSaveEntryMap = 9,
	kSaveEntryDate = 10
};

/** Header of a saved game */
enum {
	kSaveHeaderSize = 16,
	kSaveHeaderVersion = 2,
	kSaveHeaderSum = 3,
	kSaveHeaderKey = 4,
	kSaveHeaderDataSize = 6,
	kSaveHeaderChecksum = 8,
	kSaveHeaderMap = 10
};

/** Commands of the File menu */
enum {
	kFileSaveCurrent,
	kFileSaveTo,
	kFileSaveAs,
	kFileLoad,
	kFileDelete
};

/** The number has two digits. The name without the extension is valid for the original too. */
static const char *const kSavePattern = "kox##.rec";

/**
 * ICP host function 0x5B
 * List the saved games. They are in the ScummVM saves directory, from kox00.rec
 * to kox99.rec
 *
 * @return the number of saved games
 */
uint XentarEngine::saveListFiles() {
	if (_icpScript.getCommonWord(kCommonSaveList) == 0)
		_icpScript.setCommonVariable(kCommonSaveList, _icpScript.nearAlloc(kSaveListSize));

	const uint16 list = _icpScript.getCommonWord(kCommonSaveList);
	Common::SaveFileManager *saveFiles = _system->getSavefileManager();
	Common::StringArray names = saveFiles->listSavefiles(kSavePattern);
	Common::sort(names.begin(), names.end());

	uint count = 0;
	uint16 entry = list;
	for (uint i = 0; i < names.size() && count < kSaveListMax; ++i) {
		Common::String name(names[i].c_str(), names[i].findFirstOf('.'));
		name.toUppercase();

		byte header[kSaveHeaderSize] = { 0 };
		uint32 date = 0;
		Common::ScopedPtr<Common::InSaveFile> file(saveFiles->openForLoading(names[i]));
		if (file) {
			file->read(header, sizeof(header));
			date = saveGetDate(*file);
		}

		for (uint j = 0; j < kSaveEntrySize; ++j)
			_icpScript.setByte(entry + j, j < name.size() ? name[j] : 0);
		_icpScript.setByte(entry + kSaveEntryMap, header[kSaveHeaderMap]);
		_icpScript.setWord(entry + kSaveEntryDate, date & 0xFFFF);
		_icpScript.setWord(entry + kSaveEntryDate + 2, date >> 16);

		entry += kSaveEntrySize;
		++count;
	}
	_icpScript.setByte(entry, 0);

	const uint16 order = _icpScript.getCommonWord(kCommonSaveOrder);
	if (order != 0)
		saveSortList(list, count, order - 1);

	return count;
}

// Get the date of a saved game, packed as DOS does. It's 0 for the ones of the original, which have no ScummVM data
uint32 XentarEngine::saveGetDate(Common::InSaveFile &file) {
	const uint kFirstYear = 1980;

	ExtendedSavegameHeader header;
	if (!MetaEngine::readSavegameHeader(&file, &header))
		return 0;

	uint16 year;
	uint8 month, day, hour, minute;
	MetaEngine::decodeSavegameDate(&header, year, month, day);
	MetaEngine::decodeSavegameTime(&header, hour, minute);

	return ((year - kFirstYear) << 25) | (month << 21) | (day << 16) | (hour << 11) | (minute << 5);
}

// Keep a picture of the game before the menu of the saved games covers it
void XentarEngine::saveTakePicture() {
	_savePicture.free();
	createThumbnailFromScreen(&_savePicture);
	_saveBackground.copyFrom(*_screen);
}

void XentarEngine::saveGetPicture(Graphics::Surface &picture) {
	if (_savePicture.getPixels())
		picture.copyFrom(_savePicture);
	else
		createThumbnailFromScreen(&picture);
}

/** @return the number of the saved game chosen in the ScummVM dialog, or -1 */
int XentarEngine::saveDialog(bool isSaving) {
	GUI::SaveLoadChooser dialog(isSaving);
	PauseToken pause = pauseEngine();
	const int slot = dialog.runModalWithCurrentTarget();

	if (isSaving && slot >= 0) {
		_saveDescription = dialog.getResultString();
		if (_saveDescription.empty())
			_saveDescription = dialog.createDefaultSaveDescription(slot);
	}
	return slot;
}

/**
 * Replace the original screens after a choice in the File menu.
 * To save, the script only has to do it with the name that is set here. To load, it calls saveChooseEntry().
 *
 * @param first	line of the first command
 * @param isCancelled	set when the menu has to be shown again, like the original does
 * @return the line that the script has to use, or -1
 */
int XentarEngine::saveChooseCommand(int choice, int first, bool &isCancelled) {
	switch (choice - first) {
	case kFileSaveTo:
	case kFileSaveAs: {
		const int slot = saveDialog(true);
		if (slot < 0) {
			isCancelled = true;
			return -1;
		}
		_icpScript.setString(IcpScript::getCommonPointer(kCommonSaveName), Common::String::format("KOX%02d", slot));
		return first + kFileSaveCurrent;
	}
	case kFileDelete:
		// The dialog can also delete the saved games
		return first + kFileLoad;
	default:
		return choice;
	}
}

/**
 * Replace the original list, when the script waits for a choice in it.
 *
 * @return the key that the script expects. The selected line is set like the original does
 */
uint XentarEngine::saveChooseEntry() {
	const uint kFirstLine = 2;	// after the two arrows
	const uint kKeyEscape = 0x20;

	// The script has just drawn its list
	_screen->blitFrom(_saveBackground);

	const int slot = _startSlot >= 0 ? _startSlot : saveDialog(false);
	_startSlot = -1;
	if (slot < 0)
		return kKeyEscape;

	// Some saved games may have been deleted in the dialog
	const uint count = saveListFiles();
	const uint16 list = _icpScript.getCommonWord(kCommonSaveList);
	const Common::String name = Common::String::format("KOX%02d", slot);
	for (uint i = 0; i < count; ++i) {
		if (_icpScript.getString(list + i * kSaveEntrySize) == name) {
			_icpScript.setCommonVariable(kCommonMenuSelection, kFirstLine + i);
			return kKeyReturn;
		}
	}
	return kKeyEscape;
}

// Called by the autosave of ScummVM only. The player uses the File command
Common::Error XentarEngine::saveGameState(int slot, const Common::String &desc, bool isAutosave) {
	saveTakePicture();

	const uint32 size = kSaveHeaderSize + _icpScript.getCommonWord(kCommonSavedSize);
	const uint16 segment = farAlloc(size);
	saveWriteHeader(segment);
	const uint32 written = saveFile(Common::String::format("KOX%02d.REC", slot), segment, 0, size, &desc);
	farFree(segment);

	return written == size ? Common::kNoError : Common::kWritingFailed;
}

/**
 * ICP host function 0x5E
 * Check a saved game, decrypt it, then set the variables that it contains.
 *
 * @param segment	block given by farAlloc()
 * @return 0, or the number of the check that failed
 */
uint XentarEngine::saveCheckHeader(uint16 segment) {
	const uint kVersion = 1;

	Common::Array<byte> *block = getFarBlock(segment);
	const uint size = _icpScript.getCommonWord(kCommonSavedSize);
	if (!block || block->size() < kSaveHeaderSize + size)
		error("XentarEngine::saveCheckHeader: Wrong block %u", segment);

	const byte *header = block->data();
	if (header[0] != 'K' || header[1] != 'X')
		return 1;
	if (header[kSaveHeaderVersion] != kVersion)
		return 2;

	byte headerSum = 0;
	for (uint i = 0; i < kSaveHeaderSize; ++i)
		headerSum += header[i];
	if (headerSum != 0)
		return 3;
	if (READ_LE_UINT16(header + kSaveHeaderDataSize) != size)
		return 4;

	byte *data = block->data() + kSaveHeaderSize;
	byte xorKey = header[kSaveHeaderKey];
	byte addKey = header[kSaveHeaderKey + 1];
	byte sum = 0;
	byte xorSum = 0;
	for (uint i = 0; i < size; ++i) {
		data[i] = (byte)(data[i] - addKey) ^ xorKey;
		sum += data[i];
		xorSum ^= data[i];
		xorKey += addKey + 0x49;
		addKey ^= xorKey ^ 0xC5;
	}
	if (sum != header[kSaveHeaderChecksum] || xorSum != header[kSaveHeaderChecksum + 1])
		return 5;

	// This pointer depends on the version of the game that saved. The script of the map sets it again
	const uint16 objectsEnd = _icpScript.getCommonWord(kCommonObjectsEnd);
	for (uint i = 0; i < size; ++i)
		_icpScript.setCommonByte(kCommonSavedStart + i, data[i]);
	_icpScript.setCommonVariable(kCommonObjectsEnd, objectsEnd);

	return 0;
}

/**
 * ICP host function 0x5D
 * Prepare a saved game: copy the variables after the header, and encrypt them.
 *
 * @param segment	block given by farAlloc()
 */
void XentarEngine::saveWriteHeader(uint16 segment) {
	const byte kVersion = 1;

	Common::Array<byte> *block = getFarBlock(segment);
	const uint size = _icpScript.getCommonWord(kCommonSavedSize);
	if (!block || block->size() < kSaveHeaderSize + size)
		error("XentarEngine::saveWriteHeader: Wrong block %u", segment);

	byte *header = block->data();
	const uint16 key = 0x4879 + _icpScript.getCommonWord(kCommonClock64);
	memset(header, 0, kSaveHeaderSize);
	header[0] = 'K';
	header[1] = 'X';
	header[kSaveHeaderVersion] = kVersion;
	WRITE_LE_UINT16(header + kSaveHeaderKey, key);
	WRITE_LE_UINT16(header + kSaveHeaderDataSize, size);
	header[kSaveHeaderMap] = _icpScript.getCommonByte(kCommonMap);

	byte *data = header + kSaveHeaderSize;
	byte xorKey = key & 0xFF;
	byte addKey = key >> 8;
	byte sum = 0;
	byte xorSum = 0;
	for (uint i = 0; i < size; ++i) {
		const byte value = _icpScript.getCommonByte(kCommonSavedStart + i);
		sum += value;
		xorSum ^= value;
		data[i] = (value ^ xorKey) + addKey;
		xorKey += addKey + 0x49;
		addKey ^= xorKey ^ 0xC5;
	}
	header[kSaveHeaderChecksum] = sum;
	header[kSaveHeaderChecksum + 1] = xorSum;

	// The sum of the bytes of the header is 0
	byte headerSum = 0;
	for (uint i = 0; i < kSaveHeaderSize; ++i)
		headerSum += header[i];
	header[kSaveHeaderSum] = -headerSum;
}

/**
 * ICP host function 0xE9
 * Save a block given by farAlloc() in the ScummVM saves directory.
 * Unlike the original, only the names from KOX00 to KOX99 are accepted, because
 * ScummVM gives a number to each saved game. The original ignores the data that ScummVM adds
 * at the end: the date, the playing time, a description and a picture.
 *
 * @param autosaveName	description of an automatic save, or nullptr
 * @return the number of bytes written, 0 when it fails
 */
uint32 XentarEngine::saveFile(const Common::String &name, uint16 segment, uint16 offset, uint32 size, const Common::String *autosaveName) {
	const Common::String fileName = getSaveFileName(name);
	if (!fileName.matchString(kSavePattern, true)) {
		warning("XentarEngine::saveFile: %s isn't a name from KOX00.REC to KOX99.REC", name.c_str());
		return 0;
	}

	const Common::Array<byte> *block = getFarBlock(segment);
	if (!block || offset > block->size() || size > block->size() - offset)
		error("XentarEngine::saveFile: Can't save %u bytes in %s", size, name.c_str());

	Common::ScopedPtr<Common::OutSaveFile> file(_system->getSavefileManager()->openForSaving(fileName, false));
	if (!file)
		return 0;

	const uint32 written = file->write(block->data() + offset, size);
	Common::String description = _saveDescription;
	if (autosaveName)
		description = *autosaveName;
	else if (description.empty() || ConfMan.getBool("originalsaveload"))
		description = Common::String(name.c_str(), name.findFirstOf('.'));
	getMetaEngine()->appendExtendedSave(file.get(), getTotalPlayTime(), description, autosaveName != nullptr);
	return file->err() ? 0 : written;
}

// ICP host function 0x60
// Delete a saved game.
uint XentarEngine::saveDelete(const Common::String &name) {
	const uint kFileNotFound = 2;
	const Common::String fileName = getSaveFileName(name);

	// Only the saved games can be deleted
	if (!fileName.matchString(kSavePattern, true) || !_system->getSavefileManager()->removeSavefile(fileName))
		return kFileNotFound;
	return 0;
}

/** @return the first name, from KOX01 to KOX99, that no saved game has, or an empty string */
Common::String XentarEngine::saveGetFreeName() const {
	for (uint i = 1; i <= kSaveListMax; ++i) {
		const Common::String name = Common::String::format("KOX%02u", i);
		if (!fileExists(name + ".REC"))
			return name;
	}
	return Common::String();
}

bool XentarEngine::isSaveName(const Common::String &name) {
	return name.hasSuffixIgnoreCase(".REC");
}

/** Get the name of a file in the ScummVM saves directory, from the name that the scripts use */
Common::String XentarEngine::getSaveFileName(const Common::String &name) {
	Common::String fileName(name);
	fileName.toLowercase();
	return fileName;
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
