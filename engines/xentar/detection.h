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

#ifndef XENTAR_DETECTION_H
#define XENTAR_DETECTION_H

#include "engines/advancedDetector.h"

namespace Xentar {

enum XentarFeatures {
	/** CD release: speech, and no code wheel protection */
	GF_CD = 1 << 0,
	/** The NR-18 patch is installed (KX.ADV and KRPICA.VOL) */
	GF_NR18 = 1 << 1,
	/** KX.EXE and KXICP.VOL of the NR-18 patch, which are older than 1.08A */
	GF_OLD_SCRIPTS = 1 << 2
};

struct XentarGameDescription {
	AD_GAME_DESCRIPTION_HELPERS(desc);

	ADGameDescription desc;

	uint32 features;
};

#define GAMEOPTION_ORIGINAL_SAVELOAD	GUIO_GAMEOPTIONS1

extern const PlainGameDescriptor xentarGames[];
extern const XentarGameDescription gameDescriptions[];

} // End of namespace Xentar

class XentarMetaEngineDetection : public AdvancedMetaEngineDetection<Xentar::XentarGameDescription> {
public:
	XentarMetaEngineDetection();
	~XentarMetaEngineDetection() override {}

	const char *getName() const override {
		return "xentar";
	}

	const char *getEngineName() const override {
		return "Knights of Xentar";
	}

	const char *getOriginalCopyright() const override {
		return "Knights of Xentar (C) 1994 Megatech Software";
	}
};

#endif
