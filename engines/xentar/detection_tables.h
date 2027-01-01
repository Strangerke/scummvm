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

namespace Xentar {

const PlainGameDescriptor xentarGames[] = {
	{ "xentar", "Knights of Xentar" },
	{ nullptr, nullptr }
};

// KXPIC4.VOL tells the CD from the floppy release: 20 pictures were redrawn or re-encoded.
// KX.ADV unlocks the uncensored pictures (KR*.VOL), it comes with the NR-18 patch.

const XentarGameDescription gameDescriptions[] = {
	// CD release, version 1.08A (sold as "v2.0")
	{
		{
			"xentar",
			"v1.08A CD",
			AD_ENTRY3s("KX.EXE",     "1d89cd66884dbf750a6d08a637bfba78", 93192,
					   "KXICP.VOL",  "a931f33ddc834b3fc33802df7d45909e", 505760,
					   "KXPIC4.VOL", "244787f829af5c7e4d6122998316d1f1", 643854),
			Common::EN_ANY,
			Common::kPlatformDOS,
			ADGF_UNSTABLE | ADGF_CD,
			GUIO2(GUIO_NOMIDI, GAMEOPTION_ORIGINAL_SAVELOAD)
		},
		GF_CD
	},

	// CD release with the NR-18 patch, 1.08A scripts
	{
		{
			"xentar",
			"v1.08A CD NR-18",
			AD_ENTRY4s("KX.EXE",     "1d89cd66884dbf750a6d08a637bfba78", 93192,
					   "KXICP.VOL",  "a931f33ddc834b3fc33802df7d45909e", 505760,
					   "KXPIC4.VOL", "244787f829af5c7e4d6122998316d1f1", 643854,
					   "KX.ADV",     "a2b8e1b9d6ed6624af660d851d52fcb9", 52),
			Common::EN_ANY,
			Common::kPlatformDOS,
			ADGF_UNSTABLE | ADGF_CD,
			GUIO2(GUIO_NOMIDI, GAMEOPTION_ORIGINAL_SAVELOAD)
		},
		GF_CD | GF_NR18
	},

	// CD release with all the files of the NR-18 patch, which bring back the 1.08 scripts
	{
		{
			"xentar",
			"v1.08 CD NR-18",
			AD_ENTRY4s("KX.EXE",     "4e4b35c78b112452b5741ee96bb2c64e", 92792,
					   "KXICP.VOL",  "f668111bb25d52b57761523337a92251", 505696,
					   "KXPIC4.VOL", "244787f829af5c7e4d6122998316d1f1", 643854,
					   "KX.ADV",     "a2b8e1b9d6ed6624af660d851d52fcb9", 52),
			Common::EN_ANY,
			Common::kPlatformDOS,
			ADGF_UNSTABLE | ADGF_CD,
			GUIO2(GUIO_NOMIDI, GAMEOPTION_ORIGINAL_SAVELOAD)
		},
		GF_CD | GF_NR18 | GF_OLD_SCRIPTS
	},

	// Floppy release, version 1.08A
	{
		{
			"xentar",
			"v1.08A Floppy",
			AD_ENTRY3s("KX.EXE",     "1d89cd66884dbf750a6d08a637bfba78", 93192,
					   "KXICP.VOL",  "a931f33ddc834b3fc33802df7d45909e", 505760,
					   "KXPIC4.VOL", "d8c60db47865e0e8fd22bba0c31333fd", 614581),
			Common::EN_ANY,
			Common::kPlatformDOS,
			ADGF_UNSTABLE,
			GUIO3(GUIO_NOMIDI, GUIO_NOSPEECH, GAMEOPTION_ORIGINAL_SAVELOAD)
		},
		0
	},

	// Floppy release with the NR-18 patch, 1.08A scripts
	{
		{
			"xentar",
			"v1.08A Floppy NR-18",
			AD_ENTRY4s("KX.EXE",     "1d89cd66884dbf750a6d08a637bfba78", 93192,
					   "KXICP.VOL",  "a931f33ddc834b3fc33802df7d45909e", 505760,
					   "KXPIC4.VOL", "d8c60db47865e0e8fd22bba0c31333fd", 614581,
					   "KX.ADV",     "a2b8e1b9d6ed6624af660d851d52fcb9", 52),
			Common::EN_ANY,
			Common::kPlatformDOS,
			ADGF_UNSTABLE,
			GUIO3(GUIO_NOMIDI, GUIO_NOSPEECH, GAMEOPTION_ORIGINAL_SAVELOAD)
		},
		GF_NR18
	},

	// Floppy release with all the files of the NR-18 patch, which bring back the 1.08 scripts
	{
		{
			"xentar",
			"v1.08 Floppy NR-18",
			AD_ENTRY4s("KX.EXE",     "4e4b35c78b112452b5741ee96bb2c64e", 92792,
					   "KXICP.VOL",  "f668111bb25d52b57761523337a92251", 505696,
					   "KXPIC4.VOL", "d8c60db47865e0e8fd22bba0c31333fd", 614581,
					   "KX.ADV",     "a2b8e1b9d6ed6624af660d851d52fcb9", 52),
			Common::EN_ANY,
			Common::kPlatformDOS,
			ADGF_UNSTABLE,
			GUIO3(GUIO_NOMIDI, GUIO_NOSPEECH, GAMEOPTION_ORIGINAL_SAVELOAD)
		},
		GF_NR18 | GF_OLD_SCRIPTS
	},

	// Demo. It has no scripts, the sequence is hard-coded in KXDEMO.EXE
	{
		{
			"xentar",
			"Demo",
			AD_ENTRY2s("KXDEMO.EXE", "c2402b493c35a4247b7df810cd55e51d", 49162,
					   "KDPIC.VOL",  "c60ea060c08bc541ed3073aa5aad9147", 323696),
			Common::EN_ANY,
			Common::kPlatformDOS,
			ADGF_UNSTABLE | ADGF_DEMO,
			GUIO1(GUIO_NOMIDI)
		},
		0
	},

	{ AD_TABLE_END_MARKER, 0 }
};

} // End of namespace Xentar
