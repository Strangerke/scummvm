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

#include "common/config-manager.h"
#include "common/savefile.h"
#include "common/system.h"
#include "common/translation.h"
#include "engines/advancedDetector.h"
#include "gui/ThemeEval.h"
#include "gui/widget.h"
#include "gui/widgets/popup.h"
#include "xentar/detection.h"
#include "xentar/xentar.h"

namespace Xentar {

#define SPEEDS { _s("0 (fast)"), "1", "2", "3", "4", "5", "6", "7", "8", _s("9 (slow)"), nullptr }

const Setting kSettings[] = {
	{ "map_type", _s("Map type:"), _s("Show the maps from above, or in perspective"),
		kCommon3dMode, true, 0, { "2D", "3D", nullptr } },
	{ "walk_speed", _s("Walk speed:"), _s("Speed of the characters on the maps"),
		kCommonWalkSpeed, false, 4, SPEEDS },
	{ "battle_speed", _s("Battle speed:"), _s("Speed of the battles"),
		kCommonFightSpeed, false, 4, SPEEDS },
	{ "move_after_battle", _s("Move after battle:"), _s("Keep walking after a battle when a direction key is still pressed"),
		kCommonStopAfterFight, true, 0, { _s("Move"), _s("Stop"), nullptr } },
	{ "message_font", _s("Message font:"), _s("Font of the messages"),
		kCommonMessageFont, false, 0, { _s("Modern"), _s("Ancient"), nullptr } },
	{ "saves_order", _s("Order of the saves:"), _s("Order of the list in the original save/load screens"),
		kCommonSaveOrder, false, 0, { _s("No sort"), _s("Filename"), _s("Filename (reverse)"),
		_s("Date (old to new)"), _s("Date (new to old)"), nullptr } },
	{ nullptr, nullptr, nullptr, 0, false, 0, { nullptr } }
};

#undef SPEEDS

int settingGet(const Setting &setting, const Common::String &domain) {
	int count = 0;
	while (setting.values[count])
		++count;

	const int value = ConfMan.hasKey(setting.configOption, domain) ? ConfMan.getInt(setting.configOption, domain) : setting.defaultValue;
	return (value >= 0 && value < count) ? value : setting.defaultValue;
}

} // End of namespace Xentar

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

/** The options of the game: a checkbox, and the settings of its System menu */
class XentarOptionsWidget : public GUI::OptionsContainerWidget {
public:
	XentarOptionsWidget(GuiObject *boss, const Common::String &name, const Common::String &domain) :
			OptionsContainerWidget(boss, name, "XentarGameOptionsDialog", domain) {
		const ExtraGuiOption &option = optionsList[0].option;
		_originalSaveLoad = new GUI::CheckboxWidget(widgetsBoss(), _dialogLayout + "." + option.configOption, _(option.label), _(option.tooltip));

		for (const Xentar::Setting *setting = Xentar::kSettings; setting->configOption; ++setting) {
			const Common::String widget = _dialogLayout + "." + setting->configOption;
			GUI::StaticTextWidget *text = new GUI::StaticTextWidget(widgetsBoss(), widget + "_desc", _(setting->label), _(setting->tooltip));
			text->setAlign(Graphics::kTextAlignRight);

			GUI::PopUpWidget *popUp = new GUI::PopUpWidget(widgetsBoss(), widget, _(setting->tooltip));
			for (uint i = 0; setting->values[i]; ++i)
				popUp->appendEntry(_(setting->values[i]), i);
			_popUps.push_back(popUp);
		}
	}

	void load() override {
		const ExtraGuiOption &option = optionsList[0].option;
		_originalSaveLoad->setState(ConfMan.hasKey(option.configOption, _domain) ? ConfMan.getBool(option.configOption, _domain) : option.defaultState);
		for (uint i = 0; i < _popUps.size(); ++i)
			_popUps[i]->setSelectedTag(Xentar::settingGet(Xentar::kSettings[i], _domain));
	}

	bool save() override {
		ConfMan.setBool(optionsList[0].option.configOption, _originalSaveLoad->getState(), _domain);
		for (uint i = 0; i < _popUps.size(); ++i)
			ConfMan.setInt(Xentar::kSettings[i].configOption, _popUps[i]->getSelectedTag(), _domain);
		return true;
	}

protected:
	void defineLayout(GUI::ThemeEval &layouts, const Common::String &layoutName, const Common::String &overlayedLayout) const override {
		layouts.addDialog(layoutName, overlayedLayout);
		layouts.addLayout(GUI::ThemeLayout::kLayoutVertical).addPadding(0, 0, 0, 0);
		layouts.addWidget(optionsList[0].option.configOption, "Checkbox");
		for (const Xentar::Setting *setting = Xentar::kSettings; setting->configOption; ++setting) {
			layouts.addLayout(GUI::ThemeLayout::kLayoutHorizontal).addPadding(0, 0, 0, 0);
			layouts.addWidget(Common::String(setting->configOption) + "_desc", "OptionsLabel");
			layouts.addWidget(setting->configOption, "PopUp").closeLayout();
		}
		layouts.closeLayout().closeDialog();
	}

private:
	GUI::CheckboxWidget *_originalSaveLoad;
	Common::Array<GUI::PopUpWidget *> _popUps;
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

	GUI::OptionsContainerWidget *buildEngineOptionsWidget(GUI::GuiObject *boss, const Common::String &name, const Common::String &target) const override {
		return new XentarOptionsWidget(boss, name, target);
	}

	bool hasFeature(MetaEngineFeature f) const override {
		return f != kSimpleSavesNames && AdvancedMetaEngine::hasFeature(f);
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
