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

#include "engines/advancedDetector.h"
#include "xentar/detection.h"
#include "xentar/xentar.h"

class XentarMetaEngine : public AdvancedMetaEngine<Xentar::XentarGameDescription> {
public:
	const char *getName() const override {
		return "xentar";
	}

	Common::Error createInstance(OSystem *syst, Engine **engine, const Xentar::XentarGameDescription *desc) const override {
		*engine = new Xentar::XentarEngine(syst, desc);
		return Common::kNoError;
	}

	void getSavegameThumbnail(Graphics::Surface &thumb) override {
		static_cast<Xentar::XentarEngine *>(g_engine)->saveGetPicture(thumb);
	}
};

#if PLUGIN_ENABLED_DYNAMIC(XENTAR)
REGISTER_PLUGIN_DYNAMIC(XENTAR, PLUGIN_TYPE_ENGINE, XentarMetaEngine);
#else
REGISTER_PLUGIN_STATIC(XENTAR, PLUGIN_TYPE_ENGINE, XentarMetaEngine);
#endif
