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

#include "common/savefile.h"
#include "common/system.h"
#include "common/translation.h"
#include "engines/advancedDetector.h"
#include "xentar/detection.h"
#include "xentar/xentar.h"

static const ADExtraGuiOptionsMap optionsList[] = {
	{
		GAMEOPTION_ORIGINAL_SAVELOAD,
		{
			_s("Use original save/load screens"),
			_s("Use the original save/load screens instead of the ScummVM ones"),
			"originalsaveload",
			false,
			0,
			0
		}
	},
	AD_EXTRA_GUI_OPTIONS_TERMINATOR
};

class XentarMetaEngine : public AdvancedMetaEngine<Xentar::XentarGameDescription> {
public:
	const char *getName() const override {
		return "xentar";
	}

	Common::Error createInstance(OSystem *syst, Engine **engine, const Xentar::XentarGameDescription *desc) const override {
		*engine = new Xentar::XentarEngine(syst, desc);
		return Common::kNoError;
	}

	const ADExtraGuiOptionsMap *getAdvancedExtraGuiOptions() const override {
		return optionsList;
	}

	bool hasFeature(MetaEngineFeature f) const override {
		// TODO: Load a saved game from the launcher
		return f != kSimpleSavesNames && f != kSupportsLoadingDuringStartup && AdvancedMetaEngine::hasFeature(f);
	}

	int getMaximumSaveSlot() const override {
		return 99;
	}

	// The names are valid for the original too
	Common::String getSavegameFile(int saveGameIdx, const char *target) const override {
		return saveGameIdx == kSavegameFilePattern ? "kox##.rec" : Common::String::format("kox%02d.rec", saveGameIdx);
	}

	SaveStateList listSaves(const char *target) const override {
		SaveStateList saves;
		for (int slot = 0; slot <= getMaximumSaveSlot(); ++slot) {
			const SaveStateDescriptor desc = querySaveMetaInfos(target, slot);
			if (desc.getSaveSlot() != -1)
				saves.push_back(desc);
		}
		return saves;
	}

	SaveStateDescriptor querySaveMetaInfos(const char *target, int slot) const override {
		const SaveStateDescriptor desc = AdvancedMetaEngine::querySaveMetaInfos(target, slot);
		// The saved games of the original only have a name
		if (desc.getSaveSlot() == -1 && g_system->getSavefileManager()->exists(getSavegameFile(slot, target)))
			return SaveStateDescriptor(this, slot, Common::String::format("KOX%02d", slot));
		return desc;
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
