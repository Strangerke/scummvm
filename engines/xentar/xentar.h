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

#ifndef XENTAR_XENTAR_H
#define XENTAR_XENTAR_H

#include "common/array.h"
#include "engines/engine.h"
#include "graphics/screen.h"

#include "xentar/gph.h"
#include "xentar/icpscript.h"
#include "xentar/text.h"
#include "xentar/vol.h"

namespace Xentar {

struct XentarGameDescription;

class XentarEngine : public Engine {
public:
	XentarEngine(OSystem *syst, const XentarGameDescription *gameDesc);
	~XentarEngine() override;

	Common::Error run() override;
	bool hasFeature(EngineFeature f) const override;

	bool callHostFunction(uint16 function, const Common::Array<uint16> &args, uint16 &result);

private:
	const XentarGameDescription *_gameDescription;
	VolumeManager _volumes;
	GphDecoder _gph;
	IcpScript _icpScript;
	TextBank _systemTexts;
	TextBank _scriptTexts;
	bool _scriptHasTexts;	///< the voices of a script need its texts
	Graphics::Screen *_screen;

	/** Upload 16 packed colors. */
	void setPalette16(const byte *palette);

	/**
	 * Draw the first picture of a GPH file.
	 *
	 * @return false when the entry is empty
	 */
	bool gphLoadDraw(uint volume, uint entry, PaletteMode paletteMode = kPaletteShow);

	uint16 volOpenEntry(uint volume, uint entry);
	uint32 loadFile(const Common::String &name, uint16 segment, uint16 offset, uint16 position, uint32 size);
	bool textLoadForScript(uint script);
	void icpRunScript(uint script, uint16 arg);
};

} // End of namespace Xentar

#endif
