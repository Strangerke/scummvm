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
#include "common/file.h"
#include "common/ptr.h"
#include "common/textconsole.h"

#include "xentar/vol.h"

namespace Xentar {

static const char *const volumeNames[kVolCount] = {
	"CEL", "MAP", "SEQ", "CHP", "DAT", "FACE", "OPEN", "END", "ENM", "ETC",
	"EMI", "ICP", "TXE", "ASQ", "PICA", "PIC1", "PIC2", "PIC3", "PIC4", "OPENF",
	"DEMOF", "PIC", "PICA", "ASQ", "KEY", "EFF0", "EFF1"
};

Common::SeekableReadStream *VolumeManager::open(uint volume, bool useRatedArt, bool quiet) const {
	Common::ScopedPtr<Common::File> file(new Common::File());

	// Same order as the original: the game directory (hard disk), then the KR and KX
	// directories of the CD. The path matters, as KXV1 has another KXEND.VOL (speech)
	for (int subDirectory = 0; subDirectory < 2; ++subDirectory) {
		for (int rated = useRatedArt ? 1 : 0; rated >= (quiet ? 1 : 0); --rated) {
			const char letter = rated ? 'R' : (_isDemo ? 'D' : 'X');
			Common::Path path(Common::String::format("K%c%s.VOL", letter, volumeNames[volume]));
			if (subDirectory)
				path = Common::Path(Common::String::format("K%c", letter)).join(path);

			if (file->open(path))
				return file.release();
		}
	}

	return nullptr;
}

/**
 * Open a volume at the start of an entry.
 *
 * @param size	size of the entry
 * @param quiet	only look for the uncensored volume, and return nullptr when it is missing
 * @return the volume, or nullptr when the entry is empty. To be deleted by the caller.
 */
Common::SeekableReadStream *VolumeManager::openEntry(uint volume, uint entry, bool useRatedArt, uint32 &size, bool quiet) const {
	if (volume >= kVolCount)
		error("VolumeManager::openEntry: Invalid volume %u", volume);

	Common::ScopedPtr<Common::SeekableReadStream> stream(open(volume, useRatedArt, quiet));
	if (!stream && quiet)
		return nullptr;
	if (!stream)
		error("VolumeManager::openEntry: Volume %s not found", volumeNames[volume]);

	// The end of an entry is the start of the next one, so the last slot only holds an end
	const uint32 slotCount = stream->readUint32LE() / 4;
	if (entry >= slotCount || entry + 1 >= slotCount)
		error("VolumeManager::openEntry: No entry %u in volume %s", entry, volumeNames[volume]);

	stream->seek(entry * 4);
	const uint32 start = stream->readUint32LE();
	const uint32 end = stream->readUint32LE();

	if (start == 0 || end < start || end > (uint32)stream->size())
		error("VolumeManager::openEntry: Invalid entry %u in volume %s", entry, volumeNames[volume]);

	size = end - start;
	if (size == 0)
		return nullptr;

	stream->seek(start);
	return stream.release();
}

/**
 * Load an entry of a volume. As in the original, a missing volume or an invalid
 * entry is a fatal error.
 *
 * @param useRatedArt	look for the uncensored volume (KR*.VOL) first
 * @return the entry, or nullptr when it is empty. To be deleted by the caller.
 */
Common::SeekableReadStream *VolumeManager::load(uint volume, uint entry, bool useRatedArt) const {
	uint32 size;
	Common::ScopedPtr<Common::SeekableReadStream> stream(openEntry(volume, entry, useRatedArt, size));
	if (!stream)
		return nullptr;

	debug(2, "Loading entry %u of volume %s, %u bytes", entry, volumeNames[volume], size);

	return stream->readStream(size);
}

/**
 * Load an entry of a volume of voices.
 *
 * @return the entry, or nullptr when there is no such voice. To be deleted by the caller.
 */
Common::SeekableReadStream *VolumeManager::loadVoice(uint directory, const char *name, uint entry) const {
	Common::File file;
	const Common::String volume = Common::String::format("KX%s.VOL", name);
	if (!file.open(Common::Path(_isDemo ? volume : Common::String::format("KXV%u/", directory) + volume)))
		return nullptr;

	if (entry + 1 >= file.readUint32LE() / 4)
		return nullptr;

	file.seek(entry * 4);
	const uint32 start = file.readUint32LE();
	const uint32 end = file.readUint32LE();
	if (start == 0 || end <= start)
		return nullptr;

	debug(2, "Loading voice %u of volume %s, %u bytes", entry, name, end - start);

	file.seek(start);
	return file.readStream(end - start);
}

} // End of namespace Xentar
