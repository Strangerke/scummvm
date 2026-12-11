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

#include "castlx/castlx.h"
#include "castlx/detection.h"
#include "castlx/console.h"
#include "castlx/fonts.h"
#include "common/scummsys.h"
#include "common/config-manager.h"
#include "common/debug-channels.h"
#include "common/file.h"
#include "common/system.h"
#include "engines/util.h"
#include "graphics/cursorman.h"
#include "graphics/font.h"
#include "graphics/fontman.h"
#include "graphics/palette.h"
#include "graphics/paletteman.h"
#include "graphics/wincursor.h"

namespace Castlx {

CastlxEngine *g_engine;

CastlxEngine::CastlxEngine(OSystem *syst, const ADGameDescription *gameDesc) : Engine(syst),
	_gameDescription(gameDesc), _rnd("Castlx") {
	g_engine = this;

	// Add the game folder to the search manager path variable
	const Common::FSNode gameDataDir(ConfMan.getPath("path"));

	SearchMan.addSubDirectoryMatching(gameDataDir, "SONG1");
	SearchMan.addSubDirectoryMatching(gameDataDir, "GESTION1");
	SearchMan.addSubDirectoryMatching(gameDataDir, "SPRIT1/PC");
	
	_surfaceF = _surfaceV = nullptr;
	_surfaceB = nullptr;
	_gstPtr = nullptr;
	_curGstPtr = nullptr;
	_song0 = _song1 = nullptr;
	_lastFileSize = 0;
	_nativeCallDepth = 0;
	_word2A302 = nullptr;
	_backgroundImgPtr = nullptr;
	_gstEndPtr = nullptr;

	for (int i = 0; i < 128; ++i) {
		_keyPressed[i] = 0;
		_keyReleasePending[i] = 0;
	}
	_keycode = 0;
	_buttonReleasePending = 0;
	_lastTimerMillis = _lastPresentMillis = _lastRetraceMillis = _lastYieldMillis = 0;
	_timerAccum = 0;

	for (int i = 0; i < 63; ++i) {
		_opcodes[i]._keyword = "";
		_opcodes[i]._opcodePtr = nullptr;
	}

	_label._keyword = "";
	_label._gstLabelPtr = nullptr;
	_mousePosX = _mousePosY = 0;
	_oldMousePosX = _oldMousePosY = 0;
	_mouseMinX = _mouseMaxX = 0;
	_mouseMinY = _mouseMaxY = 0;

	for (int i = 0; i < 16; ++i) {
		_defineArray[i]._name = "";
		_defineArray[i]._value = 0;
	}

	_paletteFctStart = _paletteFctCounter = 0;
	_filename = "";

	_postGstSegment = nullptr;
	for (int i = 0; i < 5; ++i)
		_spritePtr[i] = _postGstSegment;

	for (int i = 0; i < 768; ++i) {
		_unkPalette[i] = 0;
		_unkPalette2[i] = 0;
		_unkPalette3[i] = 0;
	}

	for (int i = 0; i < 3; ++i) {
		_blendingCol1[i] = 60;
		_unkCol2[i] = 60;
	}

	_flagEnableHotspots = 0;
	_mouseButtonStatus = 0;

	for (int i = 0; i < 14; ++i)
		_hardcodedLogic[i] = nullptr;

	_opCopyY = _opCopyX = 0;
	_opCopyHeight = _opCopyWidth = 0;
	_dirtyY = _dirtyX = _dirtyHeight = _dirtyWidth = 0;
	_blitOpaqueOnce = 0;
	_int8Counter3 = 0;
	_byte2C0BC = 0;
	_activeSoundFl = 0;
	_word2C0A8 = 0;
	for (int i = 0; i < 8; ++i)
		_word2C0AA[i] = 0;
	_byte2C0BE = 0;
	_byte2C0F3 = 0;
	_roomFileNumber = 0;
	_displayMessageRect = 0;
	
	for (int i = 0; i < 256; ++i)
		_blending1Map[i] = 0;
	_byte2C0BF = 0;

	_hotspotX = _hotspotY = 0;
	_hotspotWidth = _hotspotHeight = 0;
	_msgPosY = _msgPosX = 0;
	_hotspotHit = 0;
	
	_selectedObjectFlags = 0;
	_anyObjectSlot = 0;
	_messageDuration = 0;
	_lastQueueSlot = -1;
	_roomChanged = false;
	_messageMaxLineLength = 0;
	_blitBoundaryMinX = _blitBoundaryMinY = 0;
	_blitBoundaryMaxX = 320;
	_blitBoundaryMaxY = 400;

	_centerMessage = false;
	_boundaryType = 0;
	_messageType = -1;
	_actionMenuY = 130;
	_actionMenuX = 30;
	_actionMenuMode = 0;
	_lastActionShown = -1;
	_hoveredActionBox = 0;
	_hotspotName = "";

	_kitchenDrawerOpen = 0;
	_cellarLightLevel = 0;
	_blitDissolveOnce = 0;
	_dissolveLevel = 0;

	for (int i = 0; i < 62; ++i) {
		_inventory[i] = 0;
		_trashbin[i] = 0;
	}

	// Room 00 flags
	_ageChecked = false;
	// Room 01 flags
	_selectedObjectId = -1;
	memset(_savedPalette, 0, sizeof(_savedPalette));
	memset(_flags, 0, sizeof(_flags));
	_pendingRoom = -1;
	memset(_inventorySavedPalette, 0, sizeof(_inventorySavedPalette));
	_savedSpriteBank2 = nullptr;
	_int8SlowCounter2 = 0;
	_tickCount = 0;
	
	initMessages();
}

CastlxEngine::~CastlxEngine() {
	delete _screen;
	delete[] _gstPtr;
	delete[] _song0;
	delete[] _song1;
	delete[] _backgroundImgPtr;
	if (_surfaceF)
		_surfaceF->free();
	if (_surfaceV)
		_surfaceV->free();
	if (_surfaceB)
		_surfaceB->free();
	
	delete _surfaceF;
	delete _surfaceV;
	delete _surfaceB;
}

uint32 CastlxEngine::getFeatures() const {
	return _gameDescription->flags;
}

Common::String CastlxEngine::getGameId() const {
	return _gameDescription->gameId;
}

int CastlxEngine::skipNoiseInString(byte **bufferPtr) {
	byte *oldPtr = *bufferPtr;
	byte *curPtr = *bufferPtr;

	byte curByte = *curPtr;
	while (curByte != 0 && curByte != 0xA && curByte != 0xD) {
		if (curByte == '=' || curByte == '.' || curByte == '"' || curByte == '\'' || curByte <= 0x20) {
			curByte = *++curPtr;
			continue;
		}
		*bufferPtr = curPtr;
		return 1;
	}
	*bufferPtr = oldPtr;
	return 0;
}

void CastlxEngine::skipEndOfLine(byte **bufferPtr) {
	byte *curPtr = *bufferPtr;

	byte curByte = *curPtr;
	while (curByte != 0 && curByte != 0xA && curByte != 0xD)
			curByte = *++curPtr;

	*bufferPtr = curPtr;
}

int CastlxEngine::parseString(byte **bufferPtr) {
	byte *curPtr = *bufferPtr;
	byte curByte = *curPtr;

	if (curByte == '\'' || curByte == '"') {
		int retVal = *++curPtr;
		curPtr += 2;
		*bufferPtr = curPtr;
		return retVal;
	}

	if (curByte == 'h' || curByte == 'H') {
		int retVal = 0;
		for (int i = 0; i < 4; ++i) {
			retVal <<= 4;
			curByte = *++curPtr;
			if (curByte >= 'a' && curByte <= 'z')
				curByte &= 0xDF;

			if (curByte >= 0x41)
				curByte -= 0x37;
			else
				curByte -= 0x30;

			retVal += curByte;
		}
		*bufferPtr = curPtr;
		return retVal;
	}

	if (curByte == '_') {
		++curPtr;
		*bufferPtr = curPtr;
		Common::String defName = copyBuffer(bufferPtr);
		for (int i = 0; i < 16; ++i) {
			if (_defineArray[i]._name.equalsIgnoreCase(defName))
				return i;
		}
		error("parseString - parsing error, defName %s not found", defName.c_str());
	}

	if (curByte == 'x' || curByte == 'X') {
		++curPtr;
		*bufferPtr = curPtr;
		return _mousePosX;
	}

	if (curByte == 'y' || curByte == 'Y') {
		++curPtr;
		*bufferPtr = curPtr;
		return _mousePosY;
	}

	int retval = 0;
	for (int i = 0; i < 5; ++i) {
		if (curByte < 0x30 || curByte > 0x39)
			break;

		retval *= 10;
		retval += (curByte - 0x30);
		curByte = *++curPtr;
	}
	*bufferPtr = curPtr;
	return retval;
}

Common::String CastlxEngine::copyBuffer(byte **srcBufferPtr) {
	Common::String destStr = "";
	byte* curPtr = *srcBufferPtr;
	byte curByte = *curPtr;
	// Note: In comparison to the original, added a check on '=' in order to reuse this function in various places.
	// This shouldn't be an issue, but this is a reminder in case a problem appears with a missing substring containing '='
	while (curByte != 0xA && curByte != 0xD && curByte != '#' && curByte != ' ' && curByte != '\'' && curByte != '"' && curByte !=0x9 && curByte != '=') {
		destStr += curByte;
		curByte = *++curPtr;
	}

	*srcBufferPtr = curPtr;
	return destStr;
}

/**
 * @brief Wait for the next vertical retrace (70 Hz on VGA), then show the visible page
 */
void CastlxEngine::waitRetrace() {
	uint32 now = _system->getMillis();
	uint32 next = _lastRetraceMillis + 14;
	if (now < next && next - now <= 14)
		_system->delayMillis(next - now);
	_lastRetraceMillis = _system->getMillis();

	pollInput();
	presentScreen(true);
}

void CastlxEngine::setPartialPalette(byte *palette) {
	waitRetrace();
	_system->getPaletteManager()->setPalette(palette + _paletteFctStart * 3, _paletteFctStart, _paletteFctCounter);
}

/**
 * @brief Fade the current palette (_unkPalette2) to black, using _unkPalette3 (OTEPALETTE)
 * @note Despite its name, this is a fade out
*/
void CastlxEngine::fadeInPalette2() {
	debugC(5, kDebugGraphics, "fadeInPalette2");

	int start = _paletteFctStart * 3;
	int counter = _paletteFctCounter * 3;
	for (int16 factor = 256; factor >= 0; factor -= 16) {
		for (int i = 0; i < counter; ++i) {
			_unkPalette3[start + i] = (_unkPalette2[start + i] * factor) >> 8;
		}
		waitRetrace();
		setPartialPalette(_unkPalette3);
	}

	for (int i = 0; i < counter; ++i)
		_unkPalette2[start + i] = 0;
}

/**
 * @brief Fade from black to palPtr, using _unkPalette2 (METPALETTE)
 * @note Despite its name, this is a fade in
 * @param palPtr Base of the target palette (the range start is added here)
*/
void CastlxEngine::fadeOutPalette2(byte *palPtr) {
	debugC(5, kDebugGraphics, "fadeOutPalette2");
	int start = _paletteFctStart * 3;
	int counter = _paletteFctCounter * 3;
	for (int16 factor = 0; factor <= 256; factor += 8) {
		for (int i = 0; i < counter; ++i) {
			_unkPalette2[start + i] = (palPtr[start + i] * factor) >> 8;
		}
		waitRetrace();
		setPartialPalette(_unkPalette2);
	}
}

void CastlxEngine::loadImgFile(Common::String &filename) {
	_backgroundImgPtr = loadFile(filename);
}

void CastlxEngine::loadImgToSurface(byte *imgBuffer, Graphics::Surface *surface) {
	byte *curPtr = imgBuffer;
	curPtr += 32;

	for (int i = 0; i < 768; ++i)
		_unkPalette[i] = *curPtr++;

	for (int i = 0; i < 3; ++i)
		_unkPalette[i] = 0;
	
	byte *dest = (byte *)surface->getBasePtr(0,0);
	for (int y = 0; y < 400; ++y) {
		for (int x = 0; x < 320; ++x) {
			int index = (y * 640) + (2 * x);
			// Images are stored in 320x400, each pixel is doubled at display
			dest[index] = dest[index + 1] = curPtr[y * 320 + x];
		}
	}
}

void CastlxEngine::createTransparencyMapping() {
	debugC(5,kDebugGraphics, "createTransparencyMapping");
	for (int i = 0; i < 3; ++i)
		_unkCol2[i] = _blendingCol1[i];

	for (int i = 0; i < 256; ++i) {
		int _newCol1 = (_unkPalette2[3 * i] * _blendingCol1[0]) >> 8;
		int _newCol2 = (_unkPalette2[3 * i+ 1] * _blendingCol1[1]) >> 8;
		int _newCol3 = (_unkPalette2[3 * i + 2] * _blendingCol1[2]) >> 8;
		int bl = i;
		int dl = 255;
		int dh = 0;
		
		for (int j = 0; j < 256; ++j) {
			int ah = abs(_unkPalette2[3 * j] - _newCol1);
			int bh = abs(_unkPalette2[3 * j + 1] - _newCol2);
			int ch = abs(_unkPalette2[3 * j + 2] - _newCol3);

			int al = ah;
			if (al < bh)
				al = bh;
			if (al < ch)
				al = ch;

			if (al < dl) {
				bl = j;
				dl = al;
			}
		}		

		_blending1Map[i] = bl;
	}
}

/**
 * @brief Erase a message: copy its area from the clean F page to B and V
 */
void CastlxEngine::eraseMessage(DisplayStringQueue &entry) {
	if (!entry._rectHeight)
		return;

	opCOPYFB(entry._rectY, entry._rectX, entry._rectHeight, entry._rectWidth);
	opCOPYFV(entry._rectY, entry._rectX, entry._rectHeight, entry._rectWidth);
	entry._rectHeight = 0;
}

/**
 * @brief Erase the messages whose display time is over
 */
void CastlxEngine::resetDisplayStringList() {
	debugC(9, kDebugScript, "resetDisplayStringList");
	for (int i = 0; i < 5; ++i) {
		DisplayStringQueue &entry = _displayStringList[i];
		if (!entry._id)
			continue;

		DisplMessage *header = (DisplMessage *)entry._headerPtr;
		if (header && (uint16)_int8Counter3 <= header->_expiry)
			continue;

		if (header)
			header->_shownCount = 0;
		entry._id = 0;
		eraseMessage(entry);
	}
}

struct ObjectDescription {
	byte action;       // Action type, always 3 (examine)
	byte object;       // Inventory index
	byte width;        // Line length in characters
	const char *text;
};

static const char *const kObjectNames[] = {
	"GRAINE", // 0
	"FAUTEUIL", // 1
	"MARMITE", // 2
	"CASSEROLE", // 3
	"RECETTE", // 4
	"ECHELLE", // 5
	"BOUTEILLE", // 6
	"BOUTEILLE", // 7
	"VIBRO ANNELE", // 8
	"GRAND VIBRO", // 9
	"PILES", // 10
	"VIBRO REALISTE", // 11
	"LUBRIFIANT", // 12
	"VIBRO GONFLABLE", // 13
	"CORSET", // 14
	"PROTHESE", // 15
	"ENVELOPPE", // 16
	"TABLEAU", // 17
	"SERVIETTE", // 18
	"SELS DE BAIN", // 19
	"EPONGE", // 20
	"CLE EN FER", // 21
	"TIRE BOUCHON", // 22
	"LIVRE RECETTES", // 23
	"ALLUMETTES", // 24
	"AMPOULE", // 25
	"CLE VERROU", // 26
	"K7 VIDEO", // 27
	"GRAVILLONS", // 28
	"COUVERTS", // 29
	"BOUTEILLE BATEAU", // 30
	"BOUTEILLE BATEAU", // 31
	"DICTIONNAIRES", // 32
	"LIQUEUR DU PLAISIR", // 33
	"CHANDELIER", // 34
	"CENDRIER", // 35
	"CANARD", // 36
	"VASE", // 37
	"LOUPE", // 38
	"FEUILLE", // 39
	"CLE EN BRONZE", // 40
	"PARURE", // 41
	"PISTOLET", // 42
	"CHANDELIER A 5 BOUGIES", // 43
	"DISK BOMB'X", // 44
	"DISK DAL'X", // 45
	"COUPE", // 46
	"ESSENCE TEREBENTHINE", // 47
	"MESSAGE 1", // 48
	"MESSAGE 2", // 49
	"MESSAGE 3", // 50
	"MOUCHOIR", // 51
	"TOURNEVIS", // 52
	"PARFUM", // 53
	"PLAN", // 54
	"CLE COFFRE", // 55
	"TELECOMMANDE", // 56
	"VIBRO EN OR", // 57
	"CHIFFON", // 58
	"TROMBONE", // 59
	"CLE EN OR", // 60
	"TENUE EN DENTELLE", // 61
};

static const ObjectDescription kObjectDescriptions[] = {
	{ 3, 0x00, 30, "Si vos connaissances botaniques ne vous abusent pas, il s'agit de graines de Gingembre, un aphrodisiaque r\xE9put\xE9." }, // GRAINE
	{ 3, 0x17, 30, "Il s'agit d'un recueil culinaire de recettes orientales. Certaines pages sont manquantes. Le d\xE9tail de la recette et la liste des ingr\xE9""dients n'y figurent pas." }, // LIVRE RECETTES
	{ 3, 0x04, 30, "Vous d\xE9""chiffrez p\xE9niblement le texte. Mais voil\xE0 qui est int\xE9ressant : la recette de la soupe au gingembre. D'apr\xE8s l'auteur, ce mets est r\xE9put\xE9 pour ses vertus aphrodisiaques. Las, il manque la page suivante qui donne les ingr\xE9""dients. Peut-\xEAtre est-elle dans le livre?" }, // RECETTE
	{ 3, 0x18, 50, "Elle contient encore quelques allumettes." }, // ALLUMETTES
	{ 3, 0x01, 30, "Il s'agit d'un v\xE9ritable fauteuil Louis XVI." }, // FAUTEUIL
	{ 3, 0x02, 30, "C'est un mod\xE8le en fonte d'une capacit\xE9 de 6 \xE0 7 litres." }, // MARMITE
	{ 3, 0x18, 50, "Elle contient encore quelques allumettes." }, // ALLUMETTES
	{ 3, 0x05, 30, "D'une hauteur sup\xE9rieure \xE0 3m, cet objet risque de s'av\xE9rer utile. N'oubliez pas de faire attention au barreau qui semble pr\xE8t \xE0 casser..." }, // ECHELLE
	{ 3, 0x06, 30, "Cette bouteille contenait une photo de Ma\xEBva. Le clich\xE9 n'a pas r\xE9sist\xE9 au temps." }, // BOUTEILLE
	{ 3, 0x08, 30, "Vous imaginez ais\xE9ment l'utilisation de cet objet." }, // VIBRO ANNELE
	{ 3, 0x0B, 30, "Il s'agit d'un mod\xE8le $r\xE9""aliste \xE0 ventouse." }, // VIBRO REALISTE
	{ 3, 0x09, 30, "C'est un mod\xE8le classique de teinte argent\xE9""e." }, // GRAND VIBRO
	{ 3, 0x0A, 30, "Il s'agit de 2 piles de mod\xE8le R6 et de 1.5 Volt." }, // PILES
	{ 3, 0x0C, 50, "Il s'agit d'un gel gras lubrifiant." }, // LUBRIFIANT
	{ 3, 0x0D, 30, "Ce mod\xE8le comprend un dispositif de gonflage. Dernier cri!" }, // VIBRO GONFLABLE
	{ 3, 0x0F, 30, "Il s'agit du compagnon m\xE9""canique favori de la ch\xE2telaine. Il est fix\xE9 sur un support le mettant en valeur." }, // PROTHESE
	{ 3, 0x0E, 30, "Un ensemble en dentelle. En connaisseur, vous notez imm\xE9""diatement que le soutien-gorge est un 95 B." }, // CORSET
	{ 3, 0x3D, 50, "C'est un ensemble en soie noire." }, // TENUE EN DENTELLE
	{ 3, 0x10, 40, "Il s'agit d'une missive \xE9""crite par Ma\xEBva \xE0 l'attention de sa gouvernante:$$Irina, je ne retrouve plus mon ensemble en dentelle noir; L'avez-vous vu ou mis au nettoyage. Si vous le retrouvez, merci de le ranger dans l'armoire de l'autre chambre." }, // ENVELOPPE
	{ 3, 0x12, 30, "Cette serviette de bain porte l'initiale M." }, // SERVIETTE
	{ 3, 0x13, 30, "D\xE9lassants et relaxants, ils sont parfum\xE9s \xE0 la lavande et doivent teinter l'eau d'un bleu azur." }, // SELS DE BAIN
	{ 3, 0x14, 30, "C'est une v\xE9ritable $\xE9ponge synth\xE9tique !" }, // EPONGE
	{ 3, 0x19, 30, "C'est une ampoule de type halog\xE8ne mais qui semble avoir \xE9t\xE9 modifi\xE9""e artisanalement. Le filament est d'une \xE9paisseur inhabituelle." }, // AMPOULE
	{ 3, 0x1C, 30, "Cette poign\xE9""e de gravillons provient de l'all\xE9""e principale du jardin." }, // GRAVILLONS
	{ 3, 0x16, 30, "Utile si vous tombez sur une bonne bouteille." }, // TIRE BOUCHON
	{ 3, 0x1A, 30, "Cette cl\xE9 plate devrait certainement convenir \xE0 un verrou." }, // CLE VERROU
	{ 3, 0x1D, 50, "Ces couverts sont en argent massif." }, // COUVERTS
	{ 3, 0x20, 30, "Ces deux gros Roberts sont imposants. Si l'un est un classique dictionnaire de la langue fran\xE7""aise, l'autre est consacr\xE9 \xE0 la langue latine." }, // DICTIONNAIRES
	{ 3, 0x21, 30, "Liqueur du plaisir: Vous vous promettez d'y go\xFBter d\xE8s que Ma\xEBva sera retourn\xE9""e parmi nous." }, // LIQUEUR DU PLAISIR
	{ 3, 0x23, 30, "Ce cendrier est en onyx." }, // CENDRIER
	{ 3, 0x24, 30, "Il s'agit d'une poterie en terre cuite peint et d\xE9""cor\xE9 avec finesse." }, // CANARD
	{ 3, 0x29, 30, "La valeur de ce collier doit \xEAtre consid\xE9rable au vu de l'assortiment de diamants et autres pierres pr\xE9""cieuses qui l'ornent." }, // PARURE
	{ 3, 0x27, 30, "C'est une feuille de plante exotique. Sa senteur est d\xE9licieuse." }, // FEUILLE
	{ 3, 0x3B, 30, "C'est un objet anodin mais qui manque toujours quand on en a besoin!" }, // TROMBONE
	{ 3, 0x35, 30, "En provenance direct d'un grand parfumeur de Paris." }, // PARFUM
	{ 3, 0x3C, 40, "Sans doute pour ouvrir un meuble." }, // CLE EN OR
	{ 3, 0x28, 40, "Cette cl\xE9 permet d'ouvrir une des portes donnant sur le hall." }, // CLE EN BRONZE
	{ 3, 0x39, 30, "Son poids devait \xEAtre quelque peu handicapant." }, // VIBRO EN OR
	{ 3, 0x34, 40, "L'outil de base par excellence." }, // TOURNEVIS
	{ 3, 0x33, 30, "Ce mouchoir finement brod\xE9 porte la lettre M." }, // MOUCHOIR
	{ 3, 0x3A, 40, "C'est un chiffon \xE0 poussi\xE8re enduit d'un produit antistatique." }, // CHIFFON
	{ 3, 0x38, 30, "Cette t\xE9l\xE9""commande contr\xF4le le magn\xE9toscope et la t\xE9l\xE9." }, // TELECOMMANDE
	{ 3, 0x2C, 55, "Un autre jeu hilarant pour votre micro: 50 niveaux de jeu, 2 phases distinctes, ultra-convivial car jouable \xE0 4 simultan\xE9ment. Disponible aupr\xE8s de $M\xE9""diagogo, 210 rue du Faubourg St-Martin, 75010 Paris$contre 69F plus 15F de frais d'exp\xE9""dition.$N'oubliez pas de pr\xE9""ciser votre type d'ordinateur." }, // DISK BOMB'X
	{ 3, 0x2D, 55, "Encore un jeu d'action et de r\xE9""flexion coquin pour votre micro: 30 niveaux dont 15 en mode 2 joueurs. Reconstituez un puzzle dont les \xE9l\xE9ments sont \xE9parpill\xE9s dans un labyrinthe en 3D. Le puzzle prendra alors les traits d'une charmante jeune femme. Disponible aupr\xE8s de $M\xE9""diagogo, 210 rue du Faubourg St-Martin, 75010 Paris$contre 69F plus 15F de frais d'exp\xE9""dition.$N'oubliez pas de pr\xE9""ciser votre type d'ordinateur." }, // DISK DAL'X
	{ 3, 0x11, 30, "Il s'agit d'une peinture repr\xE9sentant deux amoureux enlac\xE9s. Quelle id\xE9""e d'avoir cach\xE9 ce tableau sous le lit." }, // TABLEAU
	{ 3, 0x2F, 50, "La bouteille de solvant est peu entam\xE9""e." }, // ESSENCE TEREBENTHINE
	{ 3, 0x1B, 60, "Elle comporte une \xE9tiquette \xE9""crite \xE0 la main: $            SEANCE PRIVEE No 3..." }, // K7 VIDEO
	{ 3, 0x2A, 32, "Il s'agit de vieux pistolets de collection." }, // PISTOLET
	{ 3, 0x26, 35, "Vous l'avez trouv\xE9""e dans la panoplie de Sherlock Holmes $de votre neveu!" }, // LOUPE
	{ 3, 0x2E, 35, "En cristal et finement cisel\xE9""e." }, // COUPE
};


// Index of the ladder in kObjectDescriptions: examining it sets kFlagLookLadder
static const int kLadderDescription = 7;

// Inventory slots on screen (Y, X): 6 on the first row, then 5 per row
static const int16 kInventorySlotPos[25][2] = {
	{  10,  93 }, {  10, 131 }, {  10, 169 }, {  10, 207 }, {  10, 245 }, {  10, 283 },
	{  86, 131 }, {  86, 169 }, {  86, 207 }, {  86, 245 }, {  86, 283 },
	{ 162, 131 }, { 162, 169 }, { 162, 207 }, { 162, 245 }, { 162, 283 },
	{ 238, 131 }, { 238, 169 }, { 238, 207 }, { 238, 245 }, { 238, 283 },
	{ 314, 169 }, { 314, 207 }, { 314, 245 }, { 314, 283 }
};

/**
 * @brief Inventory screen: click an object to open its action menu (use or examine). Right click or space to leave
 */
void CastlxEngine::handleInventory() {
	if (_kitchenDrawerOpen) {
		eraseAllMessages();
		return;
	}

	int savedCounter = _int8Counter3;
	_selectedObjectId = -1;
	_paletteFctStart = 0;
	_paletteFctCounter = 256;
	memcpy(_inventorySavedPalette, _unkPalette, 768);
	blackOutPalette();
	waitRetrace();
	eraseAllMessages();
	_selectedObjectFlags = 0;
	loadInventorySprites();
	cleanEvents();

	loadFullScreenImage("I90.IMG");
	_filename = "P90.PAL";
	opLOADPALETTE(219);
	drawInventoryObjects();
	switchSurfaceBuffers();
	opCOPYVB(0, 0, 400, 320);
	setPaletteFrom(_unkPalette);

	while (!shouldQuit()) {
		waitRetrace();
		int object = getInventoryObjectAtMouse();
		if (object) {
			_selectedObjectId = object - 1;
			_hotspotName = kObjectNames[_selectedObjectId];
			_actionMenuMode = 1;
			displayMouseText(nullptr);
			_actionMenuMode = 0;
			break;
		}

		// Right button or space
		if ((_mouseButtonStatus & 2) || _keyPressed[0x39])
			break;
	}

	cleanEvents();
	waitRetrace();
	blackOutPalette();
	opCOPYFB(0, 0, 400, 320);
	opCOPYFV(0, 0, 400, 320);
	memcpy(_unkPalette, _inventorySavedPalette, 768);
	if (_roomFileNumber == 4) {
		// Cellar: colors 0-218 at the current light level
		_paletteFctStart = 0;
		_paletteFctCounter = 219;
		setScaledPalette(_unkPalette, _cellarLightLevel & 0x7FFF);
		_paletteFctStart = 219;
		_paletteFctCounter = 37;
		setScaledPalette(_unkPalette + 219 * 3, 256);
	} else {
		setPaletteFrom(_unkPalette);
	}

	if (_selectedObjectId != -1)
		examineInventoryObject(_selectedObjectId);

	_mouseButtonStatus = 0;
	_flagEnableHotspots = 0;
	unloadInventorySprites();
	_int8Counter3 = savedCounter;
}

/**
 * @brief Set the whole palette to black, without changing the palette buffers
 */
void CastlxEngine::blackOutPalette() {
	static byte black[768] = { 0 };
	waitRetrace();
	_paletteFctStart = 0;
	_paletteFctCounter = 256;
	setPartialPalette(black);
}

/**
 * @brief Copy src to _unkPalette2 and show it
 */
void CastlxEngine::setPaletteFrom(const byte *src) {
	setScaledPalette(src + _paletteFctStart * 3, 256);
}

/**
 * @brief Load a full screen image on F. The room image buffer is kept
 */
void CastlxEngine::loadFullScreenImage(const Common::String &filename) {
	byte *roomImage = _backgroundImgPtr;
	_filename = filename;
	opLOADIMG();
	delete[] _backgroundImgPtr;
	_backgroundImgPtr = roomImage;
}

/**
 * @brief Inventory sprites (S90.SPR) in bank 2, instead of the action menu icons
 */
void CastlxEngine::loadInventorySprites() {
	_savedSpriteBank2 = _spritePtr[1];
	_filename = "S90.SPR";
	_spritePtr[1] = loadFile(_filename);
}

/**
 * @brief Back to the action menu icons in bank 2. The original reloads the room sprites and S91.SPR
 */
void CastlxEngine::unloadInventorySprites() {
	delete[] _spritePtr[1];
	_spritePtr[1] = _savedSpriteBank2;
	_savedSpriteBank2 = nullptr;
}

/**
 * @brief Draw the carried objects on F, 25 at most: a frame per slot, then the object
 */
void CastlxEngine::drawInventoryObjects() {
	int slot = 0;
	for (int i = 0; i < ARRAYSIZE(_inventory) && slot < ARRAYSIZE(kInventorySlotPos); ++i) {
		if (!_inventory[i])
			continue;

		_blitOpaqueOnce = 1;
		opAFFSPRITEF(0x53 + slot, 2, 0, 0);
		_blitOpaqueOnce = 1;
		opAFFSPRITEF(0x15 + i, 2, kInventorySlotPos[slot][1], kInventorySlotPos[slot][0]);
		++slot;
	}
}

/**
 * @brief On a left click, find the carried object under the mouse
 * @return Its inventory index + 1, 0 if none
 */
int CastlxEngine::getInventoryObjectAtMouse() {
	if (!(_mouseButtonStatus & 1))
		return 0;

	int slot = 0;
	for (int i = 0; i < ARRAYSIZE(_inventory) && slot < ARRAYSIZE(kInventorySlotPos); ++i) {
		if (!_inventory[i])
			continue;

		int16 y = kInventorySlotPos[slot][0];
		int16 x = kInventorySlotPos[slot][1];
		if (_mousePosY >= y && _mousePosY < y + 72 && _mousePosX >= x && _mousePosX < x + 36) {
			cleanEvents();
			return i + 1;
		}
		++slot;
	}
	return 0;
}

/**
 * @brief Action chosen on an inventory object: a full screen picture for some of them, otherwise its description
 */
void CastlxEngine::examineInventoryObject(int objectId) {
	if (_messageType == 3) {
		int image = -1;
		if (objectId == 0x36)
			image = 0;
		else if (objectId == 0x1E || objectId == 0x1F)
			image = 9;
		else if (objectId >= 0x30 && objectId <= 0x32) {
			// The 3 parts of the message, then the whole message once they are all carried
			image = 1 + objectId - 0x30;
			if (_inventory[0x30] && _inventory[0x31] && _inventory[0x32])
				image = 7;
		}

		if (image >= 0) {
			showObjectImage(image);
			return;
		}
	}

	for (int i = 0; i < ARRAYSIZE(kObjectDescriptions); ++i) {
		const ObjectDescription &desc = kObjectDescriptions[i];
		if (desc.action != _messageType || desc.object != objectId)
			continue;

		if (i == kLadderDescription)
			_flags[kFlagLookLadder] = 1;

		showCenteredMessage(desc.width, desc.text, 0, 200);
		_int8Counter3 = 0;
		_keycode = 0;
		while (!_keycode && !_mouseButtonStatus && _int8Counter3 <= 3000 && !shouldQuit())
			waitRetrace();

		cleanEvents();
		// The original restores the band 130-270
		waitRetrace();
		opCOPYFV(_dirtyY, _dirtyX, _dirtyHeight, _dirtyWidth);
		opCOPYFB(_dirtyY, _dirtyX, _dirtyHeight, _dirtyWidth);
		return;
	}
}

/**
 * @brief Show I8x.IMG full screen until a key or a click (or about 3 minutes)
 */
void CastlxEngine::showObjectImage(int image) {
	waitSlowTicks(40);
	eraseAllMessages();
	memcpy(_inventorySavedPalette, _unkPalette, 768);
	fadeInPalette2();
	switchSurfaceBuffers();
	fillRect(_surfaceF, 0, 0, 400, 320, 0);
	loadFullScreenImage(Common::String::format("I8%d.IMG", image));
	switchSurfaceBuffers();
	fadeOutPalette2(_unkPalette);
	cleanEvents();

	int end = _int8Counter3 + 0x69E8;
	_keycode = 0;
	while (!_keycode && !_mouseButtonStatus && _int8Counter3 <= end && !shouldQuit())
		waitRetrace();

	fadeInPalette2();
	waitRetrace();
	opCOPYFB(0, 0, 400, 320);
	opCOPYFV(0, 0, 400, 320);
	memcpy(_unkPalette, _inventorySavedPalette, 768);
	fadeOutPalette2(_unkPalette);
}

void CastlxEngine::checkOpenInventory() {
	// Right button or space
	if ((_mouseButtonStatus & 2) || _keyPressed[0x39])
		handleInventory();
}

void CastlxEngine::handleSoundOff() {
	debugC(9, kDebugScript, "STUB - handleSoundOff");
}

bool CastlxEngine::checkHotspot(int ax, int bx, int cx, int dx) {
	debugC(9, kDebugScript, "checkHotspot");
	// dx = Y, cx = X, ax = Y extent, bx = X extent. Upper bounds are exclusive
	_hotspotY = dx;
	_hotspotX = cx;
	_hotspotWidth = ax;
	_hotspotHeight = bx;
	_hotspotHit = 0;

	if (_mousePosY >= dx && _mousePosY < dx + ax && _mousePosX >= cx && _mousePosX < cx + bx)
		_hotspotHit = 1;

	return _hotspotHit;
}

bool CastlxEngine::setDisplayStringQueue(int16 di, int16 cx, int16 dx, Common::String message, DisplMessage *bp) {
	debugC(9, kDebugScript, "setDisplayStringQueue");
	for (int i = 0; i < 5; ++i) {
		if (!_displayStringList[i]._id) {
			_displayStringList[i]._id = di;
			_displayStringList[i]._posX = dx;
			_displayStringList[i]._posY = cx;
			_displayStringList[i]._message = message;
			_displayStringList[i]._headerPtr = bp;
			_displayStringList[i]._rectHeight = 0;
			_lastQueueSlot = i;
			return true;
		}
	}

	return false;
}

/**
 * @brief Pick a message position near the last checked hotspot, above or below it
 * @param width First byte of the message (its width), si in the original
 */
void CastlxEngine::pickMessagePosition(int16 width, int16 &y, int16 &x) {
	int16 top = _hotspotY;
	int16 bottom = top + _hotspotWidth; // _hotspotWidth holds the Y extent
	if (400 - bottom > top)
		y = bottom + 64;
	else
		y = 64;

	y += getRandom(128) - 64;
	y = CLIP<int16>(y, 0, 340);

	x = (8 + getRandom(320 - 5 * width - 16)) & 0xFFFC;
}

/**
 * @brief Message position: _msgPosY/_msgPosX, or a position near the hotspot when both are 0
 */
void CastlxEngine::getMessagePosition(DisplMessage *message, int16 &y, int16 &x) {
	y = _msgPosY;
	x = _msgPosX;
	if (!y && !x)
		pickMessagePosition(message->_width, y, x);
}

/**
 * @brief Draw a string with the message font (5 pixels per character)
 */
void CastlxEngine::drawMessageText(Graphics::Surface *surface, const Common::String &text, int16 x, int16 y, byte color) {
	for (uint i = 0; i < text.size(); ++i, x += 5) {
		byte chr = (byte)text[i];
		chr = (chr & 0x80) ? kLatin1ToFont[chr & 0x7F] : chr;
		for (int row = 0; row < 9; ++row) {
			byte bits = kMessageFont[chr][row];
			int curY = y + row;
			if (curY < 0 || curY >= 400)
				continue;
			for (int col = 0; col < 4; ++col) {
				int curX = x + col;
				if ((bits & (0x80 >> col)) && curX >= 0 && curX < 320) {
					byte *ptr = (byte *)surface->getBasePtr(curX * 2, curY);
					ptr[0] = ptr[1] = color;
				}
			}
		}
	}
}

/**
 * @brief Draw a message on F in its box, then save its area in B
 * @param width Line length in characters (first byte of the message). 0: nothing is drawn
 * @note Lines are split at spaces, '$' forces a new line. A word longer than a line cancels the message
 */
void CastlxEngine::drawMessage(byte width, const Common::String &text, int16 cx, int16 dx) {
	_messageDuration = 0;
	_messageMaxLineLength = 0;
	if (!width)
		return;

	_messageDuration = (text.size() + 1) * 16;

	Common::Array<Common::String> lines;
	uint lineStart = 0;
	int breakPos = -1;     // After the last space
	int count = 0;         // Characters in the current line
	int maxLength = 0;
	uint pos = 0;
	while (pos < text.size()) {
		char c = text[pos++];
		bool newLine = false;
		if (c == '$') {
			breakPos = pos;
			newLine = true;
		} else {
			if (c == ' ')
				breakPos = pos;
			if (++count == width) {
				if (breakPos < 0)
					return;
				newLine = true;
			}
		}

		if (newLine) {
			// The length includes the space or the '$'
			maxLength = MAX<int>(maxLength, breakPos - lineStart);
			lines.push_back(text.substr(lineStart, breakPos - 1 - lineStart));
			pos = lineStart = breakPos;
			breakPos = -1;
			count = 0;
		}
	}

	++count;
	maxLength = MAX<int>(maxLength, pos - lineStart);
	lines.push_back(text.substr(lineStart));
	if (!maxLength || maxLength < count)
		maxLength = count;
	_messageMaxLineLength = maxLength;

	int16 height = lines.size() * 10 + 5;
	int16 boxWidth = 5 * maxLength;
	if (_centerMessage) {
		dx -= height / 2;
		cx = 160 - boxWidth / 2;
	}

	drawMessageBox(dx, cx, height, boxWidth);
	for (uint i = 0; i < lines.size(); ++i) {
		int16 y = dx + 3 + 10 * i;
		drawMessageText(_surfaceF, lines[i], cx + 4, y + 1, 0);
		drawMessageText(_surfaceF, lines[i], cx + 3, y, 0xFF);
	}

	_dirtyY = dx;
	_dirtyX = cx;
	_dirtyHeight = height;
	_dirtyWidth = boxWidth;
	opCOPYFB(dx, cx, height, boxWidth);
}

/**
 * @brief Message background on F: black once if _blitOpaqueOnce, else the transparency. Framed if _displayMessageRect
 */
void CastlxEngine::drawMessageBox(int16 y, int16 x, int16 height, int16 width) {
	if (_blitOpaqueOnce) {
		fillRect(_surfaceF, y, x, height, width, 0);
		_blitOpaqueOnce = 0;
	} else {
		blendRect(_surfaceF, y, x, height, width);
	}

	if (!_displayMessageRect)
		return;

	fillRect(_surfaceF, y, x + 1, 1, width - 2, 0xFF);
	fillRect(_surfaceF, y + height - 1, x + 1, 1, width - 2, 0xFF);
	fillRect(_surfaceF, y + 1, x, height - 2, 1, 0xFF);
	fillRect(_surfaceF, y + 1, x + width - 1, height - 2, 1, 0xFF);
}

/**
 * @brief Show a message centered on (160, dx)
 */
void CastlxEngine::showCenteredMessage(byte width, const Common::String &text, int16 cx, int16 dx) {
	_centerMessage = true;
	showMessage(width, text, cx, dx);
}

/**
 * @brief Draw a message on the visible page, without flickering: it is drawn on the hidden one, which is shown meanwhile
 */
void CastlxEngine::showMessage(byte width, const Common::String &text, int16 cx, int16 dx) {
	debugC(5, kDebugScript, "showMessage");

	Graphics::Surface *back = _surfaceF;

	switchSurfaceBuffers();
	waitRetrace();
	drawMessage(width, text, cx, dx);
	_centerMessage = false;
	switchSurfaceBuffers();
	waitRetrace();

	_surfaceF = back;

	// Remember the area for eraseMessage
	if (_lastQueueSlot >= 0) {
		DisplayStringQueue &entry = _displayStringList[_lastQueueSlot];
		entry._rectY = _dirtyY;
		entry._rectX = _dirtyX;
		entry._rectHeight = _dirtyHeight;
		entry._rectWidth = _dirtyWidth;
		_lastQueueSlot = -1;
	}
}

void CastlxEngine::addHotSpotLook(int16 ax, int16 bx, int16 cx, int16 dx, DisplMessage *message) {
	debugC(9, kDebugScript, "STUB - addHotSpotLook");
	if (!_flagEnableHotspots || (_selectedObjectFlags & 0x80))
		return;

	if (!checkHotspot(ax, bx, cx, dx))
		return;

	if (!(_flagEnableHotspots & 0x80)) {
		displayMouseText(message);
		_flagEnableHotspots = 0xFF;
		if (_messageType == -1) {
			_flagEnableHotspots = 0;
			return;
		}
	}

	if (_messageType != 3) // EXAMINER
		return;

	++message->_shownCount;
	int16 msgY, msgX;
	getMessagePosition(message, msgY, msgX);

	if (setDisplayStringQueue(message->_shownCount, msgX, msgY, message->_detail, message)) {
		showMessage(message->_width, message->_detail, msgX, msgY);
		message->_expiry = _messageDuration + _int8Counter3;
		_flagEnableHotspots = 0;
	}
}

/**
 * @brief Hotspot for the "ACTIONNER" action: shows the message when it is chosen
 */
void CastlxEngine::addHotSpotUse(int16 ax, int16 bx, int16 cx, int16 dx, DisplMessage *message) {
	if (!_flagEnableHotspots || (_selectedObjectFlags & 0x80))
		return;

	if (!checkHotspot(ax, bx, cx, dx))
		return;

	if (!(_flagEnableHotspots & 0x80)) {
		displayMouseText(message);
		_flagEnableHotspots = 0xFF;
		if (_messageType == -1) {
			_flagEnableHotspots = 0;
			return;
		}
	}

	if (_messageType != 1) // ACTIONNER
		return;

	++message->_shownCount;
	int16 msgY, msgX;
	getMessagePosition(message, msgY, msgX);

	if (setDisplayStringQueue(message->_shownCount, msgX, msgY, message->_detail, message)) {
		showMessage(message->_width, message->_detail, msgX, msgY);
		message->_expiry = _messageDuration + _int8Counter3;
		_flagEnableHotspots = 0;
	}
}

/**
 * @brief Hotspot for using the selected inventory object
 * @param slot Inventory slot of the object to use, nullptr for any object (0FFFFh in the original)
 */
void CastlxEngine::addHotSpotUseObjectOn(int16 ax, int16 bx, int16 cx, int16 dx, DisplMessage *message, byte *slot) {
	if (!_flagEnableHotspots || !(_selectedObjectFlags & 0x80))
		return;

	if (slot) {
		// The object must be carried, and be the selected one (_anyObjectSlot is not tied to an object)
		if (!*slot)
			return;
		if (slot != &_anyObjectSlot && (slot - _inventory) != (_selectedObjectId & 0xFF))
			return;
	}

	if (!checkHotspot(ax, bx, cx, dx))
		return;

	cleanEvents();
	eraseMouseCursor();
	++message->_shownCount;
	int16 msgY, msgX;
	getMessagePosition(message, msgY, msgX);

	if (setDisplayStringQueue(message->_shownCount, msgX, msgY, message->_detail, message)) {
		showMessage(message->_width, message->_detail, msgX, msgY);
		message->_expiry = _messageDuration + _int8Counter3;
		_flagEnableHotspots = 0;
		_selectedObjectFlags = 0;
	}
}

void CastlxEngine::displayExit(int ax, int bx, int cx, int dx, byte scancode, DisplMessage *message) {
	debugC(9, kDebugScript, "STUB - displayExit");

	if (scancode && _keyPressed[scancode]) {
		eraseAllMessages();
		cleanEvents();
		++message->_shownCount;
		int16 msgY, msgX;
		getMessagePosition(message, msgY, msgX);

		if (setDisplayStringQueue(message->_shownCount, msgX, msgY, message->_detail, message)) {
			showMessage(message->_width, message->_detail, msgX, msgY);
			message->_expiry = _messageDuration + _int8Counter3;
		}
		return;
	}

	if (!_flagEnableHotspots || (_selectedObjectFlags & 0x80))
		return;

	if (!checkHotspot(ax, bx, cx, dx))
		return;

	if (!(_flagEnableHotspots & 0x80)) {
		displayMouseText(message);
		_flagEnableHotspots = 0xFF;
		if (_messageType == -1) {
			_flagEnableHotspots = 0;
			return;
		}
	}

	if (_messageType != 2) // ALLER VERS
		return;

	++message->_shownCount;
	int16 msgY, msgX;
	getMessagePosition(message, msgY, msgX);

	if (setDisplayStringQueue(message->_shownCount, msgX, msgY, message->_detail, message)) {
		showMessage(message->_width, message->_detail, msgX, msgY);
		message->_expiry = _messageDuration + _int8Counter3;
		_flagEnableHotspots = 0;
	}
}

int CastlxEngine::countInventoryObjects() const {
	int count = 0;
	for (int i = 0; i < 62; ++i) {
		if (_inventory[i])
			++count;
	}
	return count;
}

/**
 * @brief Hotspot for the "PRENDRE" action
 * @param inventory Inventory slot of the object, or nullptr when nothing goes in the inventory
 */
void CastlxEngine::addHotSpotTake(int ax, int bx, int cx, int dx, DisplMessage *message, byte *inventory) {
	if (!_flagEnableHotspots || (_selectedObjectFlags & 0x80))
		return;

	// Already taken, or thrown in the trash bin
	if (inventory && (*inventory || _trashbin[inventory - _inventory]))
		return;

	if (!checkHotspot(ax, bx, cx, dx))
		return;

	if (!(_flagEnableHotspots & 0x80)) {
		displayMouseText(message);
		_flagEnableHotspots = 0xFF;
		if (_messageType == -1) {
			_flagEnableHotspots = 0;
			return;
		}
	}

	if (_messageType != 0) // PRENDRE
		return;

	if (inventory) {
		if (countInventoryObjects() >= 15) {
			eraseAllMessages();
			displayInfoMessage(&_txtTooManyObjects, 60, 190);
			_flagEnableHotspots = 0;
			return;
		}
		*inventory = 1;
	}

	++message->_shownCount;
	int16 msgY, msgX;
	getMessagePosition(message, msgY, msgX);

	if (setDisplayStringQueue(message->_shownCount, msgX, msgY, message->_detail, message)) {
		showMessage(message->_width, message->_detail, msgX, msgY);
		message->_expiry = _messageDuration + _int8Counter3;
		_flagEnableHotspots = 0;
	}
}

void CastlxEngine::setBackgroundHotspot() {
	debugC(9, kDebugScript, "setBackgroundHotspot");
	_msgPosY = _msgPosX = 0;
	addHotSpotUseObjectOn(400, 320, 0, 0, &_txtNothingHappens, nullptr);
}

void CastlxEngine::setCopyRect(int16 y, int16 x, int16 height, int16 width) {
	_opCopyY = y;
	_opCopyX = x;
	_opCopyHeight = height;
	_opCopyWidth = width;
}

/**
 * @brief Read the Y X HEIGHT WIDTH parameters of a COPYxx opcode
 */
void CastlxEngine::parseCopyRect(byte **buffer) {
	skipNoiseInString(buffer);
	_opCopyY = parseString(buffer);
	skipNoiseInString(buffer);
	_opCopyX = parseString(buffer);
	skipNoiseInString(buffer);
	_opCopyHeight = parseString(buffer);
	skipNoiseInString(buffer);
	_opCopyWidth = parseString(buffer);
}

void CastlxEngine::clearDirtyRect() {
	_dirtyY = _dirtyX = _dirtyHeight = _dirtyWidth = 0;
}

/**
 * @brief Copy the _opCopy rectangle (320x400 coordinates) from src to dest
 * @note Negative positions are clipped like in the original. Clipping to the surface is an addition.
 */
void CastlxEngine::opCopySurface(Graphics::Surface *src, Graphics::Surface *dest) {
	debugC(5, kDebugGraphics, "opCopySurface y %d x %d h %d w %d", _opCopyY, _opCopyX, _opCopyHeight, _opCopyWidth);

	if (_opCopyX < 0) {
		_opCopyWidth += _opCopyX;
		_opCopyX = 0;
		if (_opCopyWidth < 0)
			_opCopyWidth = 1;
	}
	if (_opCopyY < 0) {
		_opCopyHeight += _opCopyY;
		_opCopyY = 0;
		if (_opCopyHeight < 0)
			_opCopyHeight = 1;
	}

	int maxY = MIN<int>(_opCopyY + _opCopyHeight, 400);
	int maxX = MIN<int>(_opCopyX + _opCopyWidth, 320);
	if (maxX <= _opCopyX || maxY <= _opCopyY)
		return;

	int byteWidth = (maxX - _opCopyX) * 2;
	for (int y = _opCopyY; y < maxY; ++y)
		memcpy(dest->getBasePtr(_opCopyX * 2, y), src->getBasePtr(_opCopyX * 2, y), byteWidth);
}

void CastlxEngine::setSpriteBlitBoundaries(int16 type) {
	debugC(5, kDebugGraphics, "setSpriteBlitBoundaries");

	if (type == _boundaryType)
		return;

	switch (type) {
	case 0:
		_blitBoundaryMinY = 0;
		_blitBoundaryMaxY = 400;
		break;
	case 1:
		_blitBoundaryMinY = 0;
		_blitBoundaryMaxY = 152;
		break;
	case 2:
		_blitBoundaryMinY = 0;
		_blitBoundaryMaxY = 82;
		break;
	case 3:
		_blitBoundaryMinY = 100;
		_blitBoundaryMaxY = 182;
		break;
	default:
		return;
	}
	_blitBoundaryMinX = 0;
	_blitBoundaryMaxX = 320;
	_boundaryType = type;
}

/**
 * @brief Find a sprite in a bank and read its NEXT header
 * @param data Set to the first pixel byte (planar data, 4 planes of height * width / 4 bytes)
 * @return false if the sprite has no NEXT header
 */
bool CastlxEngine::getSpriteHeader(int16 bank, int16 spriteId, byte **data, int16 &posY, int16 &posX, int16 &height, int16 &width) {
	byte *bankPtr = _spritePtr[bank - 1];
	if (!bankPtr)
		error("getSpriteHeader - sprite bank %d not loaded", bank);

	byte *entry = &bankPtr[8 * (spriteId & 0x7FFF)];
	// 32-bit offset: low word, then high word
	uint32 offset = READ_LE_UINT16(entry) + (READ_LE_UINT16(entry + 2) << 16);
	height = READ_LE_INT16(entry + 4);
	width = READ_LE_INT16(entry + 6);
	posY = posX = 0;

	byte *sprite = &bankPtr[offset];
	*data = sprite;
	// The bytes are 'TXEN' in the file
	if (READ_LE_UINT32(sprite) != MKTAG('N', 'E', 'X', 'T'))
		return false;

	posY = READ_LE_INT16(sprite + 4);
	posX = READ_LE_INT16(sprite + 6);
	height = READ_LE_INT16(sprite + 8);
	width = READ_LE_INT16(sprite + 10);
	*data = sprite + 12;
	return true;
}

/**
 * @brief Blit a sprite on _surfaceF. Position = SpriteCtrl position + header offset.
 * @note Only the default (transparent color 0) mode is implemented
 */
void CastlxEngine::blitSpriteCtrlOnSurfaceF(SpriteCtrl *spriteCtrl) {
	debugC(5, kDebugGraphics, "blitSpriteCtrlOnSurfaceF");
	setSpriteBlitBoundaries(spriteCtrl->_boundaryType);

	byte *curPtr;
	int16 offY, offX, height, width;
	if (getSpriteHeader(spriteCtrl->_spriteBank, spriteCtrl->_spriteId, &curPtr, offY, offX, height, width)) {
		spriteCtrl->_param1 += offY;
		spriteCtrl->_param2 += offX;
	}

	// _blitOpaqueOnce: opaque blit, color 0 included. Reset after use, like the original
	bool opaque = _blitOpaqueOnce != 0;
	_blitOpaqueOnce = 0;

	// _blitDissolveOnce: only the pixels whose entry in a random table is 0 are drawn
	byte dissolveTable[256];
	bool dissolve = !opaque && _blitDissolveOnce;
	_blitDissolveOnce = 0;
	if (dissolve) {
		for (int i = 0; i < 256; ++i)
			dissolveTable[i] = getRandom(_dissolveLevel);
	}
	byte pixelCount = 0;

	int16 posY = spriteCtrl->_param1;
	int16 posX = spriteCtrl->_param2;
	int planeWidth = width / 4;

	for (int plane = 0; plane < 4; ++plane) {
		for (int y = 0; y < height; ++y) {
			int destY = posY + y;
			for (int x = 0; x < planeWidth; ++x) {
				uint8 c = *curPtr++;
				int destX = posX + 4 * x + plane;
				if (dissolve && c && dissolveTable[++pixelCount])
					continue;
				if ((!c && !opaque) || destY < _blitBoundaryMinY || destY >= _blitBoundaryMaxY || destX < _blitBoundaryMinX || destX >= _blitBoundaryMaxX)
					continue;
				byte *dest = (byte *)_surfaceF->getBasePtr(destX * 2, destY);
				dest[0] = dest[1] = c;
			}
		}
	}
}

// ax = sprite Idx, bx = sprite bank
void CastlxEngine::setSpriteCtrlAndBlitOnSurfaceF(int16 ax, int16 bx, int16 cx, uint16 dx) {
	debugC(5, kDebugGraphics, "setSpriteCtrlAndBlitOnSurfaceF ax %d bx %d cx %d dx %d", ax, bx, cx, dx);
	_spriteCtrl._boundaryType = _boundaryType;
	_spriteCtrl._param1 = dx;
	_spriteCtrl._param2 = cx;
	_spriteCtrl._spriteId = ax;
	_spriteCtrl._spriteBank = bx;

	blitSpriteCtrlOnSurfaceF(&_spriteCtrl);
}

// ax = sprite Idx, bx = sprite bank
void CastlxEngine::setSpriteCtrlAndBlitOnSurfaceV(int16 ax, int16 bx, int16 cx, int16 dx) {
	Graphics::Surface *tmpSurface = _surfaceF;
	_surfaceF = _surfaceV;
	setSpriteCtrlAndBlitOnSurfaceF(ax, bx, cx, dx);
	_surfaceF = tmpSurface;	
}

int CastlxEngine::getRandom(int max) {
	return _rnd.getRandomNumber(max);
}

/**
 * @brief Wait until all mouse buttons and keys are released
*/
void CastlxEngine::cleanEvents() {
	debugC(5, kDebugScript, "cleanEvents");

	do {
		getRandom(1);
		pollInput();
		_system->delayMillis(5);
	} while ((_mouseButtonStatus || isAnyKeyPressed()) && !shouldQuit());

	_flagEnableHotspots = 0;
	_keycode = 0;
}

/**
 * @brief Advance the INT 8 counters. The original timer runs at 1193182 / 0x2000 = 145.65 Hz.
 */
void CastlxEngine::updateTimers() {
	uint32 now = _system->getMillis();
	_timerAccum += (uint64)(now - _lastTimerMillis) * 1193182;
	_lastTimerMillis = now;

	const uint64 tickUnit = 8192 * 1000;
	uint32 ticks = (uint32)(_timerAccum / tickUnit);
	_timerAccum %= tickUnit;
	_int8Counter3 += ticks;
	_int8SlowCounter2 += (_tickCount + ticks) / 3 - _tickCount / 3;
	_tickCount += ticks;
}

/**
 * @brief Show the visible page (_surfaceV). Unless forced, limited to about 60 frames per second.
 */
void CastlxEngine::presentScreen(bool force) {
	uint32 now = _system->getMillis();
	if (!force && now - _lastPresentMillis < 16)
		return;

	_lastPresentMillis = now;
	_system->copyRectToScreen(_surfaceV->getPixels(), _surfaceV->pitch, 0, 0, 640, 400);
	_system->updateScreen();
}

/**
 * @brief Replace the INT 9 and INT 33h polling of the original.
 * Releases are applied on the next call, so that a short key press is seen at least once.
 */
void CastlxEngine::pollInput() {
	for (int i = 0; i < 128; ++i) {
		if (_keyReleasePending[i]) {
			_keyPressed[i] = 0;
			_keyReleasePending[i] = 0;
		}
	}
	_mouseButtonStatus &= ~_buttonReleasePending;
	_buttonReleasePending = 0;

	Common::Event event;
	while (_eventMan->pollEvent(event)) {
		switch (event.type) {
		case Common::EVENT_KEYDOWN: {
			byte scancode = keycodeToScancode(event.kbd.keycode);
			if (scancode) {
				_keyPressed[scancode] = 0xFF;
				_keyReleasePending[scancode] = 0;
				_keycode = scancode;
			}
			break;
		}
		case Common::EVENT_KEYUP: {
			byte scancode = keycodeToScancode(event.kbd.keycode);
			if (scancode) {
				_keyReleasePending[scancode] = 1;
				_keycode = 0;
			}
			break;
		}
		case Common::EVENT_LBUTTONDOWN:
			_mouseButtonStatus |= 1;
			_buttonReleasePending &= ~1;
			break;
		case Common::EVENT_LBUTTONUP:
			_buttonReleasePending |= 1;
			break;
		case Common::EVENT_RBUTTONDOWN:
			_mouseButtonStatus |= 2;
			_buttonReleasePending &= ~2;
			break;
		case Common::EVENT_RBUTTONUP:
			_buttonReleasePending |= 2;
			break;
		default:
			break;
		}
	}

	// Like the original: X is halved (320 space), Y is kept even
	Common::Point mousePos = _eventMan->getMousePos();
	_mousePosX = CLIP<int16>(mousePos.x, _mouseMinX, _mouseMaxX) >> 1;
	_mousePosY = CLIP<int16>(mousePos.y, _mouseMinY, _mouseMaxY) & ~1;

	updateTimers();
	presentScreen(false);

	// Script busy loops (WAIT + JUMP) must not take the whole CPU
	uint32 now = _system->getMillis();
	if (now - _lastYieldMillis >= 10) {
		_lastYieldMillis = now;
		_system->delayMillis(1);
	}
}

bool CastlxEngine::isAnyKeyPressed() const {
	for (int i = 1; i < 128; ++i) {
		if (_keyPressed[i])
			return true;
	}
	return false;
}

/**
 * @brief Map a ScummVM keycode to a PC set 1 scancode (QWERTY layout), 0 if unused
 */
byte CastlxEngine::keycodeToScancode(Common::KeyCode keycode) {
	static const byte letters[26] = {
		0x1E, 0x30, 0x2E, 0x20, 0x12, 0x21, 0x22, 0x23, 0x17, 0x24, 0x25, 0x26, 0x32, // A-M
		0x31, 0x18, 0x19, 0x10, 0x13, 0x1F, 0x14, 0x16, 0x2F, 0x11, 0x2D, 0x15, 0x2C  // N-Z
	};

	if (keycode >= Common::KEYCODE_a && keycode <= Common::KEYCODE_z)
		return letters[keycode - Common::KEYCODE_a];
	if (keycode >= Common::KEYCODE_1 && keycode <= Common::KEYCODE_9)
		return 0x02 + (keycode - Common::KEYCODE_1);
	if (keycode >= Common::KEYCODE_F1 && keycode <= Common::KEYCODE_F10)
		return 0x3B + (keycode - Common::KEYCODE_F1);

	switch (keycode) {
	case Common::KEYCODE_0:         return 0x0B;
	case Common::KEYCODE_ESCAPE:    return 0x01;
	case Common::KEYCODE_BACKSPACE: return 0x0E;
	case Common::KEYCODE_TAB:       return 0x0F;
	case Common::KEYCODE_RETURN:
	case Common::KEYCODE_KP_ENTER:  return 0x1C;
	case Common::KEYCODE_LCTRL:
	case Common::KEYCODE_RCTRL:     return 0x1D;
	case Common::KEYCODE_LSHIFT:    return 0x2A;
	case Common::KEYCODE_RSHIFT:    return 0x36;
	case Common::KEYCODE_LALT:
	case Common::KEYCODE_RALT:      return 0x38;
	case Common::KEYCODE_SPACE:     return 0x39;
	case Common::KEYCODE_UP:        return 0x48;
	case Common::KEYCODE_LEFT:      return 0x4B;
	case Common::KEYCODE_RIGHT:     return 0x4D;
	case Common::KEYCODE_DOWN:      return 0x50;
	case Common::KEYCODE_DELETE:    return 0x53;
	default:                        return 0;
	}
}

/**
 * @brief Initialize display
 * The original is using a parameter as this function is also used in opRESO.
 * As this opcode isn't used in the game, I only considered the value used in
 * start(), which is 1. The is used to access multiple arrays in order to
 * set a 640x400 ModeX display.
*/
void CastlxEngine::initDisplayMode() {
	_surfaceF = new Graphics::Surface();
	_surfaceF->create(640, 400, Graphics::PixelFormat::createFormatCLUT8());
	_surfaceV = new Graphics::Surface();
	_surfaceV->create(640, 400, Graphics::PixelFormat::createFormatCLUT8());
	_surfaceB = new Graphics::Surface();
	_surfaceB->create(640, 400, Graphics::PixelFormat::createFormatCLUT8());
}

void CastlxEngine::switchSurfaceBuffers() {
	debugC(5, kDebugGraphics, "SwitchSurfaceBuffers");
	SWAP(_surfaceF, _surfaceV);
	presentScreen(true);
}

/**
 * @brief initMouse - Init mouse variables
 * @param minX 
 * @param minY 
 * @param width 
 * @param height 
*/
void CastlxEngine::initMouse(int16 minX, int16 minY, int16 width, int16 height) {
	_mouseMinX = minX;
	_mouseMinY = minY;
	_mouseMaxX = minX + width;
	_mouseMaxY = minY + height;

	// The original draws its own cursor (AFFMOUSEV/F). A system cursor with its own palette is used instead,
	// so that it doesn't depend on the room palette
	Graphics::Cursor *cursor = Graphics::makeDefaultWinCursor();
	CursorMan.replaceCursor(cursor);
	CursorMan.disableCursorPalette(false);
	CursorMan.showMouse(true);
	delete cursor;
}

/**
 * @brief setMousePosition - Set Mouse Position
 * @param posX 
 * @param posY 
*/
void CastlxEngine::setMousePosition(int16 posX, int16 posY) {
	// Mouse driver coordinates, like INT 33h/4: X in 0..639, Y in 0..199
	g_system->warpMouse(posX, posY * 2);
	_mousePosX = posX >> 1;
	_mousePosY = (posY * 2) & ~1;
}

/**
 * @brief Same registers as the original: cx = minX, dx = minY (driver X, screen Y), bx = width, ax = height
 */
void CastlxEngine::setMouseMinMax(int16 minX, int16 minY, int16 width, int16 height) {
	_mouseMinX = minX;
	_mouseMinY = minY;
	_mouseMaxX = minX + width;
	_mouseMaxY = minY + height;
}

void CastlxEngine::getMouseStateClipped() {
	pollInput();
}

/**
 * @brief Fill a rectangle (320x400 coordinates). Used by CLEARV/CLEARF with color 0
 */
void CastlxEngine::fillRect(Graphics::Surface *surface, int16 y, int16 x, int16 height, int16 width, byte color) {
	int minY = MAX<int>(y, 0), maxY = MIN<int>(y + height, 400);
	int minX = MAX<int>(x, 0), maxX = MIN<int>(x + width, 320);
	for (int curY = minY; curY < maxY; ++curY) {
		if (maxX > minX)
			memset(surface->getBasePtr(minX * 2, curY), color, (maxX - minX) * 2);
	}
}

/**
 * @brief Darken a rectangle with the transparency mapping (TRANSV/TRANSF)
 */
void CastlxEngine::blendRect(Graphics::Surface *surface, int16 y, int16 x, int16 height, int16 width) {
	int minY = MAX<int>(y, 0), maxY = MIN<int>(y + height, 400);
	int minX = MAX<int>(x, 0), maxX = MIN<int>(x + width, 320);
	for (int curY = minY; curY < maxY; ++curY) {
		byte *ptr = (byte *)surface->getBasePtr(minX * 2, curY);
		for (int i = 0; i < (maxX - minX) * 2; ++i)
			ptr[i] = _blending1Map[ptr[i]];
	}
}

void CastlxEngine::drawHorLine(Graphics::Surface *surface, int16 y, int16 x, int16 length, byte color) {
	fillRect(surface, y, x, 1, length, color);
}

void CastlxEngine::drawVertLine(Graphics::Surface *surface, int16 y, int16 x, int16 length, byte color) {
	fillRect(surface, y, x, length, 1, color);
}

/**
 * @brief Cleared (if _blitOpaqueOnce) or darkened panel on V, with a white frame
 */
void CastlxEngine::drawPanelV(int16 y, int16 x, int16 height, int16 width) {
	if (_blitOpaqueOnce) {
		fillRect(_surfaceV, y, x, height, width, 0);
		_blitOpaqueOnce = 0;
	} else {
		blendRect(_surfaceV, y, x, height, width);
	}

	drawHorLine(_surfaceV, y, x + 1, width - 2, 0xFF);
	drawHorLine(_surfaceV, y + height - 1, x + 1, width - 2, 0xFF);
	drawVertLine(_surfaceV, y + 1, x, height - 2, 0xFF);
	drawVertLine(_surfaceV, y + 1, x + width - 1, height - 2, 0xFF);
}

/**
 * @brief White frame on V (selected action)
 */
void CastlxEngine::drawFrameV(int16 y, int16 x, int16 height, int16 width) {
	drawHorLine(_surfaceV, y, x, width, 0xFF);
	drawHorLine(_surfaceV, y + height - 1, x, width, 0xFF);
	drawVertLine(_surfaceV, y, x, height, 0xFF);
	drawVertLine(_surfaceV, y, x + width, height, 0xFF);
}

/**
 * @brief Text centered on V, with the 8x8 label font
 */
void CastlxEngine::drawCenteredTextV(const Common::String &text, int16 y) {
	int16 x = 160 - 4 * text.size();
	for (uint i = 0; i < text.size(); ++i, x += 8) {
		byte chr = (byte)text[i] & 0x7F;
		for (int row = 0; row < 8; ++row) {
			if (y + row < 0 || y + row >= 400)
				continue;
			for (int col = 0; col < 8; ++col) {
				int curX = x + col;
				if ((kLabelFont[chr][row] & (0x80 >> col)) && curX >= 0 && curX < 320) {
					byte *ptr = (byte *)_surfaceV->getBasePtr(curX * 2, y + row);
					ptr[0] = ptr[1] = 0xFF;
				}
			}
		}
	}
}

static const char *const kActionNotAvailable = "Action non disponible";
static const char *const kActionNames[3][7] = {
	{ "PRENDRE", "ACTIONNER", "ALLER VERS", "EXAMINER", "INVENTAIRE", "OPTIONS", "" },
	{ kActionNotAvailable, kActionNotAvailable, "UTILISER", "EXAMINER", kActionNotAvailable, kActionNotAvailable, "" },
	{ "PRENDRE", kActionNotAvailable, kActionNotAvailable, "EXAMINER", kActionNotAvailable, kActionNotAvailable, "" }
};
// Icons in sprite bank 2 (S91.SPR)
static const int16 kActionIconIds[3][6] = {
	{ 0, 3, 18, 9, 12, 15 },
	{ 0, 3, 6, 9, 12, 15 },
	{ 0, 3, 6, 9, 12, 15 }
};

/**
 * @brief Action box under the mouse
 * @param hovered Set to the box index (0-5), 6 if none
 * @return Box number + 1 if clicked with the left button and allowed in this mode, else 0
 */
int CastlxEngine::getNewMessageType(int &hovered) {
	int16 y = _actionMenuY + 41;
	int16 x = _actionMenuX + 9;
	for (_hoveredActionBox = 1; _hoveredActionBox < 7; ++_hoveredActionBox, x += 40) {
		if (_mousePosY >= y && _mousePosY < y + 72 && _mousePosX >= x && _mousePosX < x + 40)
			break;
	}

	_selectedObjectFlags = 0;
	if (_hoveredActionBox == 7) {
		hovered = 6;
		return 0;
	}

	hovered = _hoveredActionBox - 1;
	int clicked = (_mouseButtonStatus & 1) ? _hoveredActionBox : 0;

	if (_actionMenuMode == 1 && (clicked == 1 || clicked == 2 || clicked == 5 || clicked == 6))
		clicked = 0;
	else if (_actionMenuMode == 2 && (clicked == 2 || clicked == 3 || clicked == 5 || clicked == 6))
		clicked = 0;

	if (_actionMenuMode && clicked == 3)
		_selectedObjectFlags = 0x82;

	return clicked;
}

/**
 * @brief Action name (and hotspot name) above the icons
 */
void CastlxEngine::displayActionString() {
	if (_messageType >= 0 && _messageType != _lastActionShown) {
		_blitOpaqueOnce = 1;
		drawPanelV(_actionMenuY + 10, 4, 16, 312);

		Common::String action = kActionNames[_actionMenuMode][_messageType];
		Common::String text = action;
		if (action == "UTILISER") {
			if (_messageType < 4)
				text += " " + _hotspotName;
			if (_actionMenuMode == 1 && _messageType == 2)
				text += " SUR";
		} else if (_messageType < 4) {
			bool notAvailable = (_actionMenuMode == 1 && _messageType <= 1) || (_actionMenuMode == 2 && (_messageType == 1 || _messageType == 2));
			if (!notAvailable)
				text += " " + _hotspotName;
		}

		drawCenteredTextV(text, _actionMenuY + 15);
	}

	if (_messageType == 6)
		_messageType = -1;
}

/**
 * @brief Action menu, opened when a hotspot is clicked
 * @note Moving the menu with the up/down arrows is not implemented yet
 */
void CastlxEngine::displayMouseText(DisplMessage *message) {
	debugC(5, kDebugScript, "displayMouseText %s", message ? message->_menuName.c_str() : "");
	int savedFlag = _flagEnableHotspots;
	if (message)
		_hotspotName = message->_menuName;

	_lastActionShown = -1;
	int savedCounter = _int8Counter3;
	waitRetrace();
	eraseAllMessages();

	do {
		waitRetrace();
	} while (_mouseButtonStatus && !shouldQuit());

	int16 savedX = _mousePosX;
	int16 savedY = _mousePosY;

	waitRetrace();
	_blitOpaqueOnce = 1;
	drawPanelV(_actionMenuY + 34, _actionMenuX, 86, 260);
	waitRetrace();
	displayActionString();

	for (int i = 0; i < 6; ++i) {
		_blitOpaqueOnce = 1;
		setSpriteCtrlAndBlitOnSurfaceV(kActionIconIds[_actionMenuMode][i], 2, _actionMenuX + 14 + 40 * i, _actionMenuY + 45);
	}

	if (_messageType >= 0)
		drawFrameV(_actionMenuY + 41, _actionMenuX + 40 * _messageType + 10, 72, 39);

	opCOPYVB(0, 0, 400, 320);

	setMouseMinMax(_actionMenuX + 34, _actionMenuY + 42, 506, 68);
	int16 mouseX = (_messageType < 0) ? 320 : (_messageType * 40 + 60) * 2;
	setMousePosition(mouseX + _actionMenuX - 30, (_actionMenuY + 77) >> 1);
	cleanEvents();

	for (;;) {
		waitRetrace();
		if (shouldQuit())
			return;

		int hovered;
		int clicked = getNewMessageType(hovered);
		if (hovered != _messageType) {
			_messageType = hovered;
			displayActionString();
		}

		if (clicked) {
			_messageType = clicked - 1;
			break;
		}

		if (_actionMenuMode == 0 && (_keyPressed[0x48] || _keyPressed[0x50])) {
			// TODO: the arrows move the menu up and down
			continue;
		}

		if ((_mouseButtonStatus & 2) || _keyPressed[0x39]) {
			_messageType = -1;
			break;
		}
	}

	setMouseMinMax(0, 0, 629, 399);
	if (_actionMenuMode == 0 && (_kitchenDrawerOpen || _messageType != 4)) {
		// Erase the menu: the clean page becomes visible, then is copied back on the other one
		switchSurfaceBuffers();
		waitRetrace();
		opCOPYVF(_actionMenuY + 10, 4, 16, 312);
		waitRetrace();
		opCOPYVF(_actionMenuY + 34, _actionMenuX, 86, 260);
		opCOPYVB(_actionMenuY + 10, 4, 16, 312);
		waitRetrace();
		opCOPYVB(_actionMenuY + 34, _actionMenuX, 86, 260);
		switchSurfaceBuffers();
	}

	cleanEvents();
	_mousePosY = savedY;
	_mousePosX = savedX;
	setMousePosition(savedX * 2, savedY >> 1);
	_int8Counter3 = savedCounter;

	if (_messageType == 4) {
		_messageType = -1;
		if (!_kitchenDrawerOpen) {
			blackOutPalette();
			waitRetrace();
			opCOPYFB(_actionMenuY + 10, 4, 16, 312);
			opCOPYFV(_actionMenuY + 10, 4, 16, 312);
			waitRetrace();
			opCOPYFB(_actionMenuY + 34, _actionMenuX, 86, 260);
			opCOPYFV(_actionMenuY + 34, _actionMenuX, 86, 260);
			handleInventory();
			_messageType = -1;
		}
	}

	_flagEnableHotspots = savedFlag;

	if (_messageType == 5) {
		warning("STUB - Options menu");
		_messageType = -1;
	}
}

/**
 * @brief Restore the area under the software cursor, bigger when an object is selected
 */
void CastlxEngine::eraseMouseCursor() {
	if (!_selectedObjectFlags) {
		setCopyRect(_oldMousePosY, _oldMousePosX, 11, 6);
	} else {
		// Bigger cursor when an inventory object is selected
		setCopyRect(_oldMousePosY - 1, _oldMousePosX - 1, 17, 10);
	}
	// ScummVM uses a system cursor, this is only kept for fidelity
	opCopySurface(_surfaceB, _surfaceV);
}

void CastlxEngine::displayInfoMessage(DisplMessage *info, uint16 cx, uint16 dx) {
	warning("STUB displayInfoMessage %s", info->_detail.c_str());

	if (info->_shownCount)
		return;

	++(info->_shownCount);
	if (setDisplayStringQueue(info->_shownCount, cx, dx, info->_detail, info)) {
		showMessage(info->_width, info->_detail, cx, dx);
		info->_expiry = _messageDuration + _int8Counter3;
	}
}

bool CastlxEngine::isMessageDisplayed() const {
	for (int i = 0; i < 5; ++i) {
		if (_displayStringList[i]._id)
			return true;
	}
	return false;
}

/**
 * @brief Wait for a number of slow timer ticks (48.5 Hz)
 */
void CastlxEngine::waitSlowTicks(int count) {
	_int8SlowCounter2 = 0;
	while (_int8SlowCounter2 < count && !shouldQuit())
		waitRetrace();
}

/**
 * @brief Wait for a mouse button or a key
 */
void CastlxEngine::waitForInput() {
	while (!shouldQuit()) {
		waitRetrace();
		if (_mouseButtonStatus || isAnyKeyPressed())
			return;
	}
}

void CastlxEngine::waitForClick() {
	cleanEvents();
	waitForInput();
}

/**
 * @brief Show _unkPalette2 scaled by level/256. At 0, _unkPalette2 is cleared too
 */
void CastlxEngine::fadePaletteStep(int level) {
	int start = _paletteFctStart * 3;
	int size = _paletteFctCounter * 3;
	for (int i = start; i < start + size; ++i)
		_unkPalette3[i] = (_unkPalette2[i] * level) >> 8;

	setPartialPalette(_unkPalette3);
	if (!level)
		memset(_unkPalette2 + start, 0, size);
}

/**
 * @brief _unkPalette2 = src scaled by level/256, then show it
 */
void CastlxEngine::setScaledPalette(const byte *src, int level) {
	int start = _paletteFctStart * 3;
	int size = _paletteFctCounter * 3;
	for (int i = 0; i < size; ++i)
		_unkPalette2[start + i] = (src[i] * level) >> 8;

	setPartialPalette(_unkPalette2);
}

/**
 * @brief Inverted grey palette for the first 219 colors, the others are kept
 */
void CastlxEngine::setNegativeGrayPalette() {
	for (int i = 0; i < 219; ++i) {
		byte value = MAX(MAX(_unkPalette2[i * 3], _unkPalette2[i * 3 + 1]), _unkPalette2[i * 3 + 2]);
		_unkPalette3[i * 3] = _unkPalette3[i * 3 + 1] = _unkPalette3[i * 3 + 2] = 255 - value;
	}
	memcpy(_unkPalette3 + 219 * 3, _unkPalette2 + 219 * 3, (256 - 219) * 3);

	waitRetrace();
	memcpy(_unkPalette2, _unkPalette3, 768);
	setPartialPalette(_unkPalette2);
}

/**
 * @brief Progressive fade: red goes to the brightest component, green and blue to 0. Color 255 is kept
 */
void CastlxEngine::fadeToRedPalette() {
	memcpy(_unkPalette, _unkPalette2, 768);
	for (int level = 0; level <= 256 && !shouldQuit(); ++level) {
		for (int i = 0; i < 255; ++i) {
			const byte *src = _unkPalette + i * 3;
			int maxValue = MAX(MAX(src[0], src[1]), src[2]);
			_unkPalette3[i * 3] = src[0] - (((src[0] - maxValue) * level) >> 8);
			_unkPalette3[i * 3 + 1] = src[1] - ((src[1] * level) >> 8);
			_unkPalette3[i * 3 + 2] = src[2] - ((src[2] * level) >> 8);
		}
		memcpy(_unkPalette3 + 255 * 3, _unkPalette + 255 * 3, 3);

		waitRetrace();
		memcpy(_unkPalette2, _unkPalette3, 768);
		setPartialPalette(_unkPalette2);
	}
}

/**
 * @brief Erase all the displayed messages, then clear the queue and the dirty rectangle
 */
void CastlxEngine::eraseAllMessages() {
	waitRetrace();
	for (int i = 0; i < 5; ++i) {
		DisplayStringQueue &entry = _displayStringList[i];
		if (!entry._id)
			continue;

		DisplMessage *header = (DisplMessage *)entry._headerPtr;
		if (header)
			header->_shownCount = 0;
		entry._id = 0;
		eraseMessage(entry);
	}

	clearDirtyRect();
}

/**
 * @brief Show the sprites drawn on F, keeping the last message (dirty rectangle) visible
 */
void CastlxEngine::showFrame() {
	opCOPYFB(_dirtyY, _dirtyX, _dirtyHeight, _dirtyWidth);
	opCOPYVF(_dirtyY, _dirtyX, _dirtyHeight, _dirtyWidth);

	switchSurfaceBuffers();
	waitRetrace();
	opCOPYBF(0, 0, 400, 320);
	opCOPYVB(_dirtyY, _dirtyX, _dirtyHeight, _dirtyWidth);
	clearDirtyRect();
}

void CastlxEngine::drawRoomSpriteAndShow(int idx) {
	drawRoomSprite(idx);
	showFrame();
}

void CastlxEngine::unkSoundFct(int idx) {
	warning("STUB - unkSoundFct");
}

/**
 * @brief Go to room number, after closing current room
 * @param id - Room number
*/
/**
 * @brief Load another room script. The original jumps back to the interpreter loop, dropping the native call stack
 */
void CastlxEngine::goRoom(int id) {
	handleExitRoom();
	loadGst(id);
	cleanEvents();
	_int8Counter3 = 0;
	_roomChanged = true;
}

/**
 * @brief Opcode: Load Image
 * @param buffer 
*/
void CastlxEngine::opLOADIMG(byte **buffer) {
	skipNoiseInString(buffer);
	_filename = copyBuffer(buffer);
	debugC(5, kDebugScript, "opLOADIMG %s", _filename.c_str());

	loadImgFile(_filename);
	loadImgToSurface(_backgroundImgPtr, _surfaceF);
}

void CastlxEngine::opLOADIMG() {
	debugC(5, kDebugScript, "opLOADIMG %s", _filename.c_str());

	loadImgFile(_filename);
	loadImgToSurface(_backgroundImgPtr, _surfaceF);
}

void CastlxEngine::opEXIT(byte **buffer) { warning("STUB - opEXIT"); }
void CastlxEngine::opTEMPO(byte **buffer) { warning("STUB - opTEMPO"); }
/**
 * @brief opCode : Remove palette from/to
 * @param buffer 
*/
void CastlxEngine::opOTEPALETTE(byte **buffer) {
	skipNoiseInString(buffer);
	_paletteFctStart = parseString(buffer);
	skipNoiseInString(buffer);
	_paletteFctCounter = parseString(buffer);
	fadeInPalette2();
	debugC(5, kDebugScript, "opOTEPALETTE %d %d", _paletteFctStart, _paletteFctCounter);
}

void CastlxEngine::opOTEPALETTE(int start, int end) {
	_paletteFctStart = start;
	_paletteFctCounter = end;
	fadeInPalette2();
}

/**
 * @brief Opcode: Set palette
 * @param buffer
*/
void CastlxEngine::opMETPALETTE(byte **buffer) {
	if (!_nativeCallDepth) {
		skipNoiseInString(buffer);
		_paletteFctStart = parseString(buffer);
		skipNoiseInString(buffer);
		_paletteFctCounter = parseString(buffer);
	}
	debugC(5, kDebugScript, "opMETPALETTE %d %d", _paletteFctStart, _paletteFctCounter);
	fadeOutPalette2(_unkPalette);
}

/**
 * @brief Opcode: Define
 * @param bufferPtr 
*/
void CastlxEngine::opDEF(byte **bufferPtr) {
	skipNoiseInString(bufferPtr);
	int index = parseString(bufferPtr);
	skipNoiseInString(bufferPtr);
	_defineArray[index]._name = copyBuffer(bufferPtr);

	debugC(5, kDebugScript, "opDEF - %d %s", index, _defineArray[index]._name.c_str());
}

/**
 * @brief  Opcode: set name
 * @param buffer 
*/
void CastlxEngine::opNAME(byte **buffer) {
	skipNoiseInString(buffer);
	int index = parseString(buffer);
	skipNoiseInString(buffer);
	int value = parseString(buffer);

	_defineArray[index]._value = value;

	debugC(5, kDebugScript, "opNAME - index %d set to %d", index, value);
}

void CastlxEngine::opIF(byte **buffer) { warning("opIF"); }
void CastlxEngine::opLabel(byte **buffer) { warning("opLabel"); }

/**
 * @brief Opcode: Jump to Label
 * @note This implementation differs from the one in the original, it was easier to keep track of the label and jump to it, rather than re-parsing the whole script, looking for a (random) label.
 *       Keeping the label offset and it's name is far more readable and works for all the scripts. 
 * @param buffer 
*/
void CastlxEngine::opJUMP(byte **buffer) {
	skipNoiseInString(buffer);
	Common::String targetLabel = copyBuffer(buffer);
	debugC(5, kDebugScript,"opJUMP %s", targetLabel.c_str());
	if (targetLabel.equalsIgnoreCase(_label._keyword))
		*buffer = _label._gstLabelPtr;
	else
		warning("Label not found %s (found %s)", targetLabel.c_str(), _label._keyword.c_str());
}

void CastlxEngine::opCALL(byte **buffer) { warning("opCALL"); }
void CastlxEngine::opRETURN(byte **buffer) { warning("opRETURN"); }
void CastlxEngine::opUNCALL(byte **buffer) { warning("opUNCALL"); }
void CastlxEngine::opKEY(byte **buffer) { warning("opKEY"); }
void CastlxEngine::opRESO(byte **buffer) { warning("opRESO"); }
/**
 * @brief Opcode: set timer
 * @param buffer 
*/
void CastlxEngine::opTIMER(byte **buffer) {
	skipNoiseInString(buffer);
	int delay = parseString(buffer);
	_int8Counter3 = delay;
	debugC(5, kDebugScript, "opTIMER %d", delay);
}

/**
 * @brief Followed by a loop, it corresponds to a while. Only used once in script 00
 * @param buffer 
*/
void CastlxEngine::opWAIT(byte **buffer) {
	skipNoiseInString(buffer);
	int target = parseString(buffer);

	if (_int8Counter3 <= target) {
		debugC(9, kDebugScript, "opWAIT - Condition not met %d > %d", _int8Counter3, target);
		return;
	}

	skipEndOfLine(buffer);
}

void CastlxEngine::opTIMEPLAY(byte **buffer) { warning("opTIMEPLAY"); }
void CastlxEngine::opPLAYFLI(byte **buffer) { warning("opPLAYFLI"); }
void CastlxEngine::opPLAYFLX(byte **buffer) { warning("opPLAYFLX"); }
void CastlxEngine::opCLIPPLAY(byte **buffer) { warning("opCLIPPLAY"); }
// The original draws its software cursor here. ScummVM uses a system cursor.
void CastlxEngine::opAFFMOUSEV(byte **buffer) { debugC(9, kDebugScript, "opAFFMOUSEV"); }
void CastlxEngine::opAFFMOUSEF(byte **buffer) { warning("opAFFMOUSEF"); }
/**
 * @brief Opcode: wait for retrace
 * @param buffer 
*/
void CastlxEngine::opVBL(byte **buffer) {
	waitRetrace();
}

void CastlxEngine::opDummy(byte **buffer) { warning("Unexpected call to opDummy"); }
void CastlxEngine::opOPENFLI(byte **buffer) { warning("opOPENFLI"); }
void CastlxEngine::opOPENFLX(byte **buffer) { warning("opOPENFLX"); }
void CastlxEngine::opENDPLAY(byte **buffer) { warning("opENDPLAY"); }
void CastlxEngine::opSETMOUSE(byte **buffer) { warning("opSETMOUSE"); }
void CastlxEngine::opCLIPMOUSE(byte **buffer) { warning("opCLIPMOUSE"); }

/**
 * @brief Opcode: Load GST file
 * @param buffer 
*/
void CastlxEngine::opLOAD(byte **buffer) {
	debugC(5, kDebugScript, "opLOAD");
	skipNoiseInString(buffer);
	int index = parseString(buffer);
	loadGst(index);
	cleanEvents();
	_int8Counter3 = 0;
}

/**
 * @brief Opcode: Load sprite
 * @param buffer 
*/
void CastlxEngine::opLOADSPR(byte **buffer) {
	skipNoiseInString(buffer);
	_filename = copyBuffer(buffer);
	skipNoiseInString(buffer);
	int index = parseString(buffer);

	debugC(5, kDebugScript, "opLOADSPR %s %d", _filename.c_str(), index);

	--index;
	_spritePtr[index] = loadFile(_filename);

	warning("opLOADSPR - Weird set of _backGroundImgPtr");
}

void CastlxEngine::opLOADSPR(int index) {
	debugC(5, kDebugScript, "opLOADSPR %s %d", _filename.c_str(), index);

	--index;
	_spritePtr[index] = loadFile(_filename);

	warning("opLOADSPR - Weird set of _backGroundImgPtr");
}

/**
 * @brief Opcode: Skippable delay (skipped by user input
 * @param buffer 
*/
void CastlxEngine::opPAUSE(byte **buffer) {
	skipNoiseInString(buffer);
	int delay = parseString(buffer);
	debugC(5, kDebugScript, "opPAUSE %d", delay);

	// Ends after the delay, on a mouse button or on space
	_int8Counter3 = 0;
	do {
		waitRetrace();
		if (_keyPressed[0x1D] && _keyPressed[0x2E])
			quitGame();
	} while (!shouldQuit() && !_mouseButtonStatus && !_keyPressed[0x39] && _int8Counter3 < delay);
}

/**
 * @brief Opcode: Reset sprite
 * @param buffer 
*/
void CastlxEngine::opRAZSPR(byte **buffer) {
	skipNoiseInString(buffer);
	int index = parseString(buffer);

	--index;
	byte *ptr;
	if (!index)
		ptr = _backgroundImgPtr;
	else
		ptr = _postGstSegment;

	_spritePtr[index] = ptr;
	_backgroundImgPtr = ptr;

	debugC(5, kDebugScript, "opRAZSPR %d", index);
}

void CastlxEngine::opRAZSPR(int index) {
	--index;
	byte *ptr;
	if (!index)
		ptr = _backgroundImgPtr;
	else
		ptr = _postGstSegment;

	_spritePtr[index] = ptr;
	_backgroundImgPtr = ptr;

	debugC(5, kDebugScript, "opRAZSPR %d", index);
}

void CastlxEngine::opPALNOIR(byte **buffer) { warning("opPALNOIR"); }

/**
 * @brief Opcode: Load partial palette
 * @param buffer 
*/
void CastlxEngine::opLOADPALETTE(byte **buffer) {
	skipNoiseInString(buffer);
	int param = parseString(buffer);
	skipNoiseInString(buffer);
	_filename = copyBuffer(buffer);

	_paletteFctStart = param;
	
	byte *palette = loadFile(_filename);
	for (int i = _paletteFctStart * 3, j = 0; i < 768;) {
		if (j > _lastFileSize)
			break;
		// Color values are coded on 6bits (for old 6bits DAC)
		int32 col = palette[j++];
		assert(col < 64);

		col = (col << 2) | (col >> 4);
		if (col > 255)
			col = 255;

		_unkPalette[i++] = col;
	}
	_paletteFctStart = 0;
	debugC(5,kDebugScript, "opLOADPALETTE %d %s", param, _filename.c_str());
	delete[] palette;
}

void CastlxEngine::opLOADPALETTE(int index) {
	_paletteFctStart = index;

	byte *palette = loadFile(_filename);
	for (int i = _paletteFctStart * 3, j = 0; i < 768;) {
		if (j > _lastFileSize)
			break;
		// Color values are coded on 6bits (for old 6bits DAC)
		int32 col = palette[j++];
		assert(col < 64);

		col = (col << 2) | (col >> 4);
		if (col > 255)
			col = 255;

		_unkPalette[i++] = col;
	}
	_paletteFctStart = 0;
	debugC(5, kDebugScript, "opLOADPALETTE %d %s", index, _filename.c_str());
	delete[] palette;
}

void CastlxEngine::opSETPLAY(byte **buffer) { warning("opSETPLAY"); }
void CastlxEngine::opCLOSEPLAY(byte **buffer) { warning("opCLOSEPLAY"); }
void CastlxEngine::opPALETTE(byte **buffer) { warning("opPALETTE"); }

void CastlxEngine::opSETCOLORPLAY(byte **buffer) { warning("opSETCOLORPLAY"); }

/**
 * @brief Opcode: switch between back and front screen buffer
 * @param buffer (not used)
*/
void CastlxEngine::opSWITCH(byte **buffer) {
	switchSurfaceBuffers();
}

void CastlxEngine::opMODEPLAY(byte **buffer) { warning("opMODEPLAY"); }
void CastlxEngine::opINCRUSTIMGV(byte **buffer) { warning("opINCRUSTIMGV"); }
void CastlxEngine::opINCRUSTIMGF(byte **buffer) { warning("opINCRUSTIMGF"); }
/**
 * @brief Opcode: Copy a rectangle from surfaceV to surfaceF
 * @param buffer Script parameters: Y X HEIGHT WIDTH, in 320x400 coordinates
 */
void CastlxEngine::opCOPYVF(byte **buffer) {
	parseCopyRect(buffer);
	debugC(5, kDebugScript, "opCOPYVF %d %d %d %d", _opCopyY, _opCopyX, _opCopyHeight, _opCopyWidth);
	opCopySurface(_surfaceV, _surfaceF);
}

/**
 * @brief Native call of COPYVF: same registers as the original (dx = y, cx = x, ax = height, bx = width)
 * @note A height of 0 does nothing
 */
void CastlxEngine::opCOPYVF(int16 y, int16 x, int16 height, int16 width) {
	setCopyRect(y, x, height, width);
	if (!height)
		return;

	opCopySurface(_surfaceV, _surfaceF);
}

/**
 * @brief Opcode: Copy a rectangle from surfaceF to surfaceV
 * @param buffer Script parameters: Y X HEIGHT WIDTH, in 320x400 coordinates
 */
void CastlxEngine::opCOPYFV(byte **buffer) {
	parseCopyRect(buffer);
	debugC(5, kDebugScript, "opCOPYFV %d %d %d %d", _opCopyY, _opCopyX, _opCopyHeight, _opCopyWidth);
	opCopySurface(_surfaceF, _surfaceV);
}

/**
 * @brief Native call of COPYFV: same registers as the original (dx = y, cx = x, ax = height, bx = width)
 * @note A height of 0 does nothing
 */
void CastlxEngine::opCOPYFV(int16 y, int16 x, int16 height, int16 width) {
	setCopyRect(y, x, height, width);
	if (!height)
		return;

	opCopySurface(_surfaceF, _surfaceV);
}

/**
 * @brief Opcode: Copy a rectangle from surfaceV to surfaceB
 * @param buffer Script parameters: Y X HEIGHT WIDTH, in 320x400 coordinates
 */
void CastlxEngine::opCOPYVB(byte **buffer) {
	parseCopyRect(buffer);
	debugC(5, kDebugScript, "opCOPYVB %d %d %d %d", _opCopyY, _opCopyX, _opCopyHeight, _opCopyWidth);
	opCopySurface(_surfaceV, _surfaceB);
}

/**
 * @brief Native call of COPYVB: same registers as the original (dx = y, cx = x, ax = height, bx = width)
 * @note A height of 0 does nothing
 */
void CastlxEngine::opCOPYVB(int16 y, int16 x, int16 height, int16 width) {
	setCopyRect(y, x, height, width);
	if (!height)
		return;

	opCopySurface(_surfaceV, _surfaceB);
}

/**
 * @brief Opcode: Copy a rectangle from surfaceF to surfaceB
 * @param buffer Script parameters: Y X HEIGHT WIDTH, in 320x400 coordinates
 */
void CastlxEngine::opCOPYFB(byte **buffer) {
	parseCopyRect(buffer);
	debugC(5, kDebugScript, "opCOPYFB %d %d %d %d", _opCopyY, _opCopyX, _opCopyHeight, _opCopyWidth);
	opCopySurface(_surfaceF, _surfaceB);
}

/**
 * @brief Native call of COPYFB: same registers as the original (dx = y, cx = x, ax = height, bx = width)
 * @note A height of 0 does nothing
 */
void CastlxEngine::opCOPYFB(int16 y, int16 x, int16 height, int16 width) {
	setCopyRect(y, x, height, width);
	if (!height)
		return;

	opCopySurface(_surfaceF, _surfaceB);
}

/**
 * @brief Opcode: Copy a rectangle from surfaceB to surfaceV
 * @param buffer Script parameters: Y X HEIGHT WIDTH, in 320x400 coordinates
 */
void CastlxEngine::opCOPYBV(byte **buffer) {
	parseCopyRect(buffer);
	debugC(5, kDebugScript, "opCOPYBV %d %d %d %d", _opCopyY, _opCopyX, _opCopyHeight, _opCopyWidth);
	opCopySurface(_surfaceB, _surfaceV);
}

/**
 * @brief Opcode: Copy a rectangle from surfaceB to surfaceF
 * @param buffer Script parameters: Y X HEIGHT WIDTH, in 320x400 coordinates
 */
void CastlxEngine::opCOPYBF(byte **buffer) {
	parseCopyRect(buffer);
	debugC(5, kDebugScript, "opCOPYBF %d %d %d %d", _opCopyY, _opCopyX, _opCopyHeight, _opCopyWidth);
	opCopySurface(_surfaceB, _surfaceF);
}

/**
 * @brief Native call of COPYBF: same registers as the original (dx = y, cx = x, ax = height, bx = width)
 * @note A height of 0 does nothing
 */
void CastlxEngine::opCOPYBF(int16 y, int16 x, int16 height, int16 width) {
	setCopyRect(y, x, height, width);
	if (!height)
		return;

	opCopySurface(_surfaceB, _surfaceF);
}

/**
 * @brief Opcode: Blit sprite on _surfaceV
 * @param buffer 
*/
void CastlxEngine::opAFFSPRITEV(byte **buffer) {
	skipNoiseInString(buffer);
	int param1 = parseString(buffer);
	skipNoiseInString(buffer);
	int param2 = parseString(buffer);
	skipNoiseInString(buffer);
	int spriteId = parseString(buffer);
	skipNoiseInString(buffer);
	int spriteBank = parseString(buffer);
	if (skipNoiseInString(buffer))
		_blitOpaqueOnce = parseString(buffer);
	else
		_blitOpaqueOnce = 0;

	debugC(5, kDebugScript,"opAFFSPRITEV %d %d %d index: %d [%d]", param1, param2, spriteId, spriteBank, _blitOpaqueOnce);
	
	setSpriteCtrlAndBlitOnSurfaceV(spriteId, spriteBank, param2, param1);
}

/**
 * @brief Opcode: Blit sprite on _surfaceF
 * @param buffer 
*/
void CastlxEngine::opAFFSPRITEF(byte **buffer) {
	skipNoiseInString(buffer);
	int param1 = parseString(buffer);
	skipNoiseInString(buffer);
	int param2 = parseString(buffer);
	skipNoiseInString(buffer);
	int spriteId = parseString(buffer);
	skipNoiseInString(buffer);
	int spriteBank = parseString(buffer);
	if (skipNoiseInString(buffer))
		_blitOpaqueOnce = parseString(buffer);
	else
		_blitOpaqueOnce = 0;

	debug("opAFFSPRITEF %d %d %d index: %d [%d]", param1, param2, spriteId, spriteBank, _blitOpaqueOnce);

	setSpriteCtrlAndBlitOnSurfaceF(spriteId, spriteBank, param2, param1);
}

void CastlxEngine::opAFFSPRITEF(int ax, int bx, int cx, int dx) {
	setSpriteCtrlAndBlitOnSurfaceF(ax, bx, cx, dx);
}


void CastlxEngine::opMODESPRITE(byte **buffer) { warning("opMODESPRITE"); }
/**
 * @brief Opcode: Clear a rectangle of _surfaceV (Y X HEIGHT WIDTH)
 */
void CastlxEngine::opCLEARV(byte **buffer) {
	parseCopyRect(buffer);
	fillRect(_surfaceV, _opCopyY, _opCopyX, _opCopyHeight, _opCopyWidth, 0);
}
/**
 * @brief Opcode: Clear a rectangle of _surfaceF (Y X HEIGHT WIDTH)
 */
void CastlxEngine::opCLEARF(byte **buffer) {
	parseCopyRect(buffer);
	fillRect(_surfaceF, _opCopyY, _opCopyX, _opCopyHeight, _opCopyWidth, 0);
}
void CastlxEngine::opOTEPAL(byte **buffer) { warning("opOTEPAL"); }
void CastlxEngine::opMETPAL(byte **buffer) { warning("opMETPAL"); }
void CastlxEngine::opREADMOUSE(byte **buffer) {
	debugC(5,kDebugScript, "opREADMOUSE");
	_oldMousePosX = _mousePosX;
	_oldMousePosY = _mousePosY;
	getMouseStateClipped();
}

/**
 * @brief Opcode: Call the hardcoded logic of the game
 * @param buffer 
*/
void CastlxEngine::opGAME(byte **buffer) {
	skipNoiseInString(buffer);
	int index = parseString(buffer);
	debugC(9, kDebugScript, "opGAME %d", index);

	_flagEnableHotspots = _mouseButtonStatus;
	++_nativeCallDepth;

	if (index != 0) {
		resetDisplayStringList();
		checkOpenInventory();
	}

	if (_pendingRoom != -1) {
		// A game was loaded: enter its room
		int room = _pendingRoom;
		_pendingRoom = -1;
		eraseAllMessages();
		goRoom(room);
	} else {
		(this->*_hardcodedLogic[index])();
	}

	// goRoom: the new script starts from scratch, loadGst already reset _nativeCallDepth
	if (_roomChanged) {
		_roomChanged = false;
		return;
	}

	if (index != 0) {
		handleSoundOff();
		setBackgroundHotspot();
	}
	--_nativeCallDepth;
}
/**
 * @brief Opcode: Darken a rectangle of _surfaceV with the transparency mapping (Y X HEIGHT WIDTH)
 */
void CastlxEngine::opTRANSV(byte **buffer) {
	parseCopyRect(buffer);
	blendRect(_surfaceV, _opCopyY, _opCopyX, _opCopyHeight, _opCopyWidth);
}
/**
 * @brief Opcode: Darken a rectangle of _surfaceF with the transparency mapping (Y X HEIGHT WIDTH)
 */
void CastlxEngine::opTRANSF(byte **buffer) {
	parseCopyRect(buffer);
	blendRect(_surfaceF, _opCopyY, _opCopyX, _opCopyHeight, _opCopyWidth);
}

/**
 * @brief Opcode: Handle transparency
 * @param buffer 
*/
void CastlxEngine::opTRANSPARENCE(byte **buffer) {
	debugC(5, kDebugScript, "opTRANSPARENCE");
	if (buffer) {
		_blendingCol1[0] = 110;
		_blendingCol1[1] = 110;
		_blendingCol1[2] = 110;
	}

	createTransparencyMapping();
}

void CastlxEngine::handleExitRoom() {
	warning("STUB handleExitRoom");
}

byte CastlxEngine::sub1DF1D(int param1) {
	warning("STUB - sub1DF1D %d (sound?)", param1);
	return 0;
}

byte CastlxEngine::sub1DFD0(int param1, int param2) {
	warning("STUB - sub1DFD0 %d %d (sound?)", param1, param2);
	return 0;
}

byte CastlxEngine::sub1DF8F() {
	warning("STUB - sub1DF8F (sound?)");
	return 0;
}

byte CastlxEngine::sub1DFC0(int param1, int param2, int param3) {
	warning("STUB - sub1DFC0 %d %d %d (sound?)", param1, param2, param3);
	return 0;
}

byte CastlxEngine::sub1DFDD(int param1, int param2, int param3) {
	warning("STUB - sub1DFDD %d %d %d (sound?)", param1, param2, param3);
	return 0;
}

byte CastlxEngine::sub1E01E() {
	warning("STUB - sub1E01E (sound?)");
	return 0;
}

byte CastlxEngine::sub1E033(int type, int param1, int param2, int param3) {
	switch (type) {
	case 0:
		return sub1DF1D(param1);
	case 1:
		return sub1DFD0(param1, param2);		
	case 2:
		return sub1DF8F();
	case 3:
		return sub1DFC0(param1, param2, param3);
	case 4:
		return sub1DFDD(param1, param2, param3);
	case 5:
		return sub1E01E();
	default:
		error("sub1E033 - unexpected type");
	}
}

void CastlxEngine::loadBackgroundAndSprites() {
	warning("STUB loadBackgroundAndSprites");
	opOTEPALETTE(0, 256);
	_filename = Common::String::format("I%02d.IMG", _roomFileNumber);
	opLOADIMG();
	opCOPYFV(0, 0, 400, 320);
	opRAZSPR(1);
	_filename = Common::String::format("S%02d.SPR", _roomFileNumber);
	opLOADSPR(1);
	opRAZSPR(2);
	_filename = "S91.SPR"; // inventory sprites?
	opLOADSPR(2);
	_filename = "P90.PAL";
	opLOADPALETTE(219);
	for (int i = 0; i < 3; ++i)
		_unkPalette[i] = 0;

	opCOPYFV(0, 0, 400, 320);
}

/**
 * @brief Draw sprite 'param' of bank 1 at its own position on F, then save its area in B
 */
void CastlxEngine::drawRoomSprite(int param) {
	opAFFSPRITEF(param, 1, 0, 0);

	byte *data;
	int16 posY, posX, height, width;
	getSpriteHeader(1, param, &data, posY, posX, height, width);
	opCOPYFB(posY, posX & 0xFFC, height, (width + 7) & 0xFFC);
}

void CastlxEngine::initRoom00() {
	debug("initRoom00");
	if (_ageChecked) {
		cleanEvents();
		eraseAllMessages();
		return;
	}

	_ageChecked = true;
	cleanEvents();
	++_displayMessageRect;

	displayInfoMessage(&_r00InfoAgeQuestion, 92, 250);
	_displayMessageRect = 0;

	// 0x18 = O, 0x15 = Y (addition), 0x31 = N
	for (;;) {
		waitRetrace();
		if (shouldQuit())
			return;
		if (_keyPressed[0x18] || _keyPressed[0x15]) {
			cleanEvents();
			eraseAllMessages();
			return;
		}
		if (_keyPressed[0x31])
			break;
	}

	displayInfoMessage(&_r00InfoTooYoung, 68, 200);
	cleanEvents();

	int endTime = _int8Counter3 + 750;
	_keycode = 0;
	while (!_keycode && _int8Counter3 <= endTime && !shouldQuit())
		waitRetrace();

	eraseAllMessages();
	handleExitRoom();
	fadeInPalette2();

	quitGame();
}

void CastlxEngine::initRoom01() {
	debugC(5, kDebugScript, "STUB initRoom01");
	// The sprites show the state after the action (tit pressed, seeds taken)
	if (_flags[kFlagUseTit])
		drawRoomSprite(1);

	if (_flags[kFlagTakeSeed])
		drawRoomSprite(2);

	showFrame();
	initRoomCommon();
}

/**
 * @brief Common end of the room initializations: fade in, transparency mapping, copy the screen to B and F
 * @param fadeIn - false in the cellar, which sets its own light level
 */
void CastlxEngine::initRoomCommon(bool fadeIn) {
	_paletteFctStart = 0;
	_paletteFctCounter = 256;
	if (fadeIn)
		fadeOutPalette2(_unkPalette);

	_blendingCol1[0] = _blendingCol1[1] = _blendingCol1[2] = 110;
	opTRANSPARENCE(nullptr);
	opCOPYVB(0, 0, 400, 320);
	opCOPYVF(0, 0, 400, 320);
	_int8Counter3 = 0;
}

void CastlxEngine::initRoom03() {
	if (!_flags[kFlagTakeMarmite])
		drawRoomSprite(0);

	if (_flags[kFlagUseCellarStairs])
		drawRoomSprite(3);

	if (_flags[kStatusKitchenHood] && !_flags[kFlagTakeCookingBookPage])
		drawRoomSprite(1);

	showFrame();
	_kitchenDrawerOpen = 0;
	initRoomCommon();
}
void CastlxEngine::initRoom04() {
	_cellarLightLevel = 0;
	if (_flags[kFlagCleanEngravedText])
		drawRoomSprite(4);

	if (!_flags[kFlagTakeLadder])
		drawRoomSprite(0);

	drawRoomSprite(_flags[kStatusElectricLever] ? 2 : 1);
	if (_flags[kFlagUnkFlag_0])
		drawRoomSprite(7);

	showFrame();
	// The palette stays black: hlCellar fades the light in
	initRoomCommon(false);
}
void CastlxEngine::initRoom05() { warning("STUB initRoom05"); }
void CastlxEngine::initRoom06() { warning("STUB initRoom06"); }
void CastlxEngine::initRoom07() { warning("STUB initRoom07"); }
void CastlxEngine::initRoom08() { warning("STUB initRoom08"); }
void CastlxEngine::initRoom09() { warning("STUB initRoom09"); }
void CastlxEngine::initRoom10() { warning("STUB initRoom10"); }
void CastlxEngine::initRoom11() { warning("STUB initRoom11"); }
void CastlxEngine::initRoom12() { warning("STUB initRoom12"); }
void CastlxEngine::initRoom13() { warning("STUB initRoom13"); }

void CastlxEngine::initOpcodes() {
	_opcodes[0]._keyword = "LOADIMG";
	_opcodes[0]._opcodePtr = &CastlxEngine::opLOADIMG;
	_opcodes[1]._keyword = "EXIT";
	_opcodes[1]._opcodePtr = &CastlxEngine::opEXIT;
	_opcodes[2]._keyword = "TEMPO";
	_opcodes[2]._opcodePtr = &CastlxEngine::opTEMPO;
	_opcodes[3]._keyword = "OTEPALETTE";
	_opcodes[3]._opcodePtr = &CastlxEngine::opOTEPALETTE;
	_opcodes[4]._keyword = "METPALETTE";
	_opcodes[4]._opcodePtr = &CastlxEngine::opMETPALETTE;
	_opcodes[5]._keyword = "DEF";
	_opcodes[5]._opcodePtr = &CastlxEngine::opDEF;
	_opcodes[6]._keyword = "NAME";
	_opcodes[6]._opcodePtr = &CastlxEngine::opNAME;
	_opcodes[7]._keyword = "IF";
	_opcodes[7]._opcodePtr = &CastlxEngine::opIF;
	_opcodes[8]._keyword = ":";
	_opcodes[8]._opcodePtr = &CastlxEngine::opLabel;
	_opcodes[9]._keyword = "JUMP";
	_opcodes[9]._opcodePtr = &CastlxEngine::opJUMP;
	_opcodes[10]._keyword = "CALL";
	_opcodes[10]._opcodePtr = &CastlxEngine::opCALL;
	_opcodes[11]._keyword = "RETURN";
	_opcodes[11]._opcodePtr = &CastlxEngine::opRETURN;
	_opcodes[12]._keyword = "UNCALL";
	_opcodes[12]._opcodePtr = &CastlxEngine::opUNCALL;
	_opcodes[13]._keyword = "KEY";
	_opcodes[13]._opcodePtr = &CastlxEngine::opKEY;
	_opcodes[14]._keyword = "RESO";
	_opcodes[14]._opcodePtr = &CastlxEngine::opRESO;
	_opcodes[15]._keyword = "TIMER";
	_opcodes[15]._opcodePtr = &CastlxEngine::opTIMER;
	_opcodes[16]._keyword = "WAIT";
	_opcodes[16]._opcodePtr = &CastlxEngine::opWAIT;
	_opcodes[17]._keyword = "TIMEPLAY";
	_opcodes[17]._opcodePtr = &CastlxEngine::opTIMEPLAY;
	_opcodes[18]._keyword = "PLAYFLI";
	_opcodes[18]._opcodePtr = &CastlxEngine::opPLAYFLI;
	_opcodes[19]._keyword = "PLAYFLX";
	_opcodes[19]._opcodePtr = &CastlxEngine::opPLAYFLX;
	_opcodes[20]._keyword = "CLIPPLAY";
	_opcodes[20]._opcodePtr = &CastlxEngine::opCLIPPLAY;
	_opcodes[21]._keyword = "AFFMOUSEV";
	_opcodes[21]._opcodePtr = &CastlxEngine::opAFFMOUSEV;
	_opcodes[22]._keyword = "AFFMOUSEF";
	_opcodes[22]._opcodePtr = &CastlxEngine::opAFFMOUSEF;
	_opcodes[23]._keyword = "VBL";
	_opcodes[23]._opcodePtr = &CastlxEngine::opVBL;
	_opcodes[24]._keyword = "Libre";
	_opcodes[24]._opcodePtr = &CastlxEngine::opDummy;
	_opcodes[25]._keyword = "OPENFLI";
	_opcodes[25]._opcodePtr = &CastlxEngine::opOPENFLI;
	_opcodes[26]._keyword = "OPENFLX";
	_opcodes[26]._opcodePtr = &CastlxEngine::opOPENFLX;
	_opcodes[27]._keyword = "ENDPLAY";
	_opcodes[27]._opcodePtr = &CastlxEngine::opENDPLAY;
	_opcodes[28]._keyword = "SETMOUSE";
	_opcodes[28]._opcodePtr = &CastlxEngine::opSETMOUSE;
	_opcodes[29]._keyword = "CLIPMOUSE";
	_opcodes[29]._opcodePtr = &CastlxEngine::opCLIPMOUSE;
	_opcodes[30]._keyword = "LOAD";
	_opcodes[30]._opcodePtr = &CastlxEngine::opLOAD;
	_opcodes[31]._keyword = "LOADSPR";
	_opcodes[31]._opcodePtr = &CastlxEngine::opLOADSPR;
	_opcodes[32]._keyword = "PAUSE";
	_opcodes[32]._opcodePtr = &CastlxEngine::opPAUSE;
	_opcodes[33]._keyword = "RAZSPR";
	_opcodes[33]._opcodePtr = &CastlxEngine::opRAZSPR;
	_opcodes[34]._keyword = "Libre";
	_opcodes[34]._opcodePtr = &CastlxEngine::opDummy;
	_opcodes[35]._keyword = "PALNOIR";
	_opcodes[35]._opcodePtr = &CastlxEngine::opPALNOIR;
	_opcodes[36]._keyword = "LOADPALETTE";
	_opcodes[36]._opcodePtr = &CastlxEngine::opLOADPALETTE;
	_opcodes[37]._keyword = "SETPLAY";
	_opcodes[37]._opcodePtr = &CastlxEngine::opSETPLAY;
	_opcodes[38]._keyword = "CLOSEPLAY";
	_opcodes[38]._opcodePtr = &CastlxEngine::opCLOSEPLAY;
	_opcodes[39]._keyword = "PALETTE";
	_opcodes[39]._opcodePtr = &CastlxEngine::opPALETTE;
	_opcodes[40]._keyword = "SETCOLORPLAY";
	_opcodes[40]._opcodePtr = &CastlxEngine::opSETCOLORPLAY;
	_opcodes[41]._keyword = "SWITCH";
	_opcodes[41]._opcodePtr = &CastlxEngine::opSWITCH;
	_opcodes[42]._keyword = "MODEPLAY";
	_opcodes[42]._opcodePtr = &CastlxEngine::opMODEPLAY;
	_opcodes[43]._keyword = "INCRUSTIMGV";
	_opcodes[43]._opcodePtr = &CastlxEngine::opINCRUSTIMGV;
	_opcodes[44]._keyword = "INCRUSTIMGF";
	_opcodes[44]._opcodePtr = &CastlxEngine::opINCRUSTIMGF;
	_opcodes[45]._keyword = "COPYVF";
	_opcodes[45]._opcodePtr = &CastlxEngine::opCOPYVF;
	_opcodes[46]._keyword = "COPYFV";
	_opcodes[46]._opcodePtr = &CastlxEngine::opCOPYFV;
	_opcodes[47]._keyword = "COPYVB";
	_opcodes[47]._opcodePtr = &CastlxEngine::opCOPYVB;
	_opcodes[48]._keyword = "COPYFB";
	_opcodes[48]._opcodePtr = &CastlxEngine::opCOPYFB;
	_opcodes[49]._keyword = "COPYBV";
	_opcodes[49]._opcodePtr = &CastlxEngine::opCOPYBV;
	_opcodes[50]._keyword = "COPYBF";
	_opcodes[50]._opcodePtr = &CastlxEngine::opCOPYBF;
	_opcodes[51]._keyword = "AFFSPRITEV";
	_opcodes[51]._opcodePtr = &CastlxEngine::opAFFSPRITEV;
	_opcodes[52]._keyword = "AFFSPRITEF";
	_opcodes[52]._opcodePtr = &CastlxEngine::opAFFSPRITEF;
	_opcodes[53]._keyword = "MODESPRITE";
	_opcodes[53]._opcodePtr = &CastlxEngine::opMODESPRITE;
	_opcodes[54]._keyword = "CLEARV";
	_opcodes[54]._opcodePtr = &CastlxEngine::opCLEARV;
	_opcodes[55]._keyword = "CLEARF";
	_opcodes[55]._opcodePtr = &CastlxEngine::opCLEARF;
	_opcodes[56]._keyword = "OTEPAL";
	_opcodes[56]._opcodePtr = &CastlxEngine::opOTEPAL;
	_opcodes[57]._keyword = "METPAL";
	_opcodes[57]._opcodePtr = &CastlxEngine::opMETPAL;
	_opcodes[58]._keyword = "READMOUSE";
	_opcodes[58]._opcodePtr = &CastlxEngine::opREADMOUSE;
	_opcodes[59]._keyword = "GAME";
	_opcodes[59]._opcodePtr = &CastlxEngine::opGAME;
	_opcodes[60]._keyword = "TRANSV";
	_opcodes[60]._opcodePtr = &CastlxEngine::opTRANSV;
	_opcodes[61]._keyword = "TRANSF";
	_opcodes[61]._opcodePtr = &CastlxEngine::opTRANSF;
	_opcodes[62]._keyword = "TRANSPARENCE";
	_opcodes[62]._opcodePtr = &CastlxEngine::opTRANSPARENCE;
}

void CastlxEngine::hlInit() {
	int room = _defineArray[0]._value;
	warning("hlInit %d", room);
	switch (room) {
	case 0:
		initRoom00();
		return;
	case 100:
		if (!_byte2C0BC || !_activeSoundFl) {
			_word2C0A8 = 0;
			// the rest is part of a function
			handleExitRoom();
			sub1E033(1, 0, 0, _word2C0AA[_word2C0A8]);
			sub1E033(3, 0, 0x80, 0x2800);
			_byte2C0BE = 1;
			_byte2C0BC = 1;
		}
		_byte2C0F3 = 0;
		return;
	case 101:
		handleExitRoom();
		return;
	default:
		break;
	}

	_roomFileNumber = room;
	loadBackgroundAndSprites();
	
	switch (room) {
	case 1:
		initRoom01();
		break;
	case 2:
		initRoom02();
		break;
	case 3:
		initRoom03();
		break;
	case 4:
		initRoom04();
		break;
	case 5:
		initRoom05();
		break;
	case 6:
		initRoom06();
		break;
	case 7:
		initRoom07();
		break;
	case 8:
		initRoom08();
		break;
	case 9:
		initRoom09();
		break;
	case 10:
		initRoom10();
		break;
	case 11:
		initRoom11();
		break;
	case 12:
		initRoom12();
		break;
	case 13:
		initRoom13();
		break;
	default:
		error("Unexpected room %d", room);
	}
}

void CastlxEngine::hlGate() {
	
	if (!_flags[kFlagLookTit]) {
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(34, 45, 46, 167, &_r01LookBust);
		_flags[kFlagLookTit] |= _r01LookBust._shownCount;
	}

	if (_flags[kFlagLookTit] && !_flags[kFlagUseTit]) {
		_msgPosY = _msgPosX = 0;
		addHotSpotUse(10, 9, 48, 174, &_r01UseNipple);
		_flags[kFlagUseTit] |= _r01UseNipple._shownCount;

		if (_flags[kFlagUseTit]) {
			drawRoomSpriteAndShow(1);
			unkSoundFct(7);
		}
	}

	if (!_flags[kFlagUseTit]) {
		_msgPosY = 98;
		_msgPosX = 87;
		addHotSpotLook(36, 13, 176, 242, &_r01LookGate);
	}

	if (!_flags[kFlagUseTit]) {
		_msgPosY = 98;
		_msgPosX = 87;
		displayExit(36, 13, 176, 242, 0x48, &_r01LookGate); // Up arrow
	} else {
		_msgPosY = 98;
		_msgPosX = 87;
		displayExit(36, 13, 176, 242, 0x48, &_r01ExitGate); // Up arrow
		if (_r01ExitGate._shownCount) {
			_r01ExitGate._shownCount = 0;
			goRoom(2);
			return;
		}
	}

	_msgPosY = _msgPosX = 0;
	addHotSpotLook(98, 37, 51, 45, &_r01LookStatue);
	_msgPosY = _msgPosX = 0;
	addHotSpotLook(262, 75, 27, 138, &_r01LookStatue);
	_msgPosY = _msgPosX = 0;
	addHotSpotLook(111, 102, 131, 168, &_r01LookHouse);

	if (!_flags[kFlagLookAlley]) {
		_msgPosY = 120;
		_msgPosX = 10;
		addHotSpotTake(51, 50, 139, 365, &_r01TakeGravel, &_inventory[0x1C]);
		_msgPosY = 120;
		_msgPosX = 10;
		addHotSpotTake(26, 40, 150, 339, &_r01TakeGravel, &_inventory[0x1C]);
		_msgPosY = 120;
		_msgPosX = 10;
		addHotSpotTake(20, 33, 157, 319, &_r01TakeGravel, &_inventory[0x1C]);
		_msgPosY = 120;
		_msgPosX = 10;
		addHotSpotTake(16, 24, 165, 303, &_r01TakeGravel, &_inventory[0x1C]);
		_msgPosY = 120;
		_msgPosX = 10;
		addHotSpotTake(17, 24, 172, 279, &_r01TakeGravel, &_inventory[0x1C]);		
	}

	_msgPosY = 120;
	_msgPosX = 10;
	addHotSpotLook(20, 51, 139, 365, &_r01LookAlley);
	_msgPosY = 120;
	_msgPosX = 10;
	addHotSpotLook(16, 39, 150, 339, &_r01LookAlley); // It's also 1 off compared to Take in the original
	_msgPosY = 120;
	_msgPosX = 10;
	addHotSpotLook(20, 33, 157, 319, &_r01LookAlley);
	_msgPosY = 120;
	_msgPosX = 10;
	addHotSpotLook(16, 24, 165, 303, &_r01LookAlley); // It's also 1 off compared to Take in the original
	_msgPosY = 120;
	_msgPosX = 10;
	addHotSpotLook(17, 24, 172, 279, &_r01LookAlley);
	_flags[kFlagLookAlley] |= _r01LookAlley._shownCount;

	_msgPosY = 0;
	_msgPosX = 0;
	addHotSpotLook(121, 136, 82, 279, &_r01LookLawn);

	if (!_flags[kFlagTakeSeed]) {
		_msgPosY = 120;
		_msgPosX = 0;
		addHotSpotTake(34, 18, 240, 322, &_r01TakeSeeds, &_inventory[0]);
		_flags[kFlagTakeSeed] |= _r01TakeSeeds._shownCount;
		if (_flags[kFlagTakeSeed])
			drawRoomSpriteAndShow(2);
	}

	_msgPosY = 0;
	_msgPosX = 0;
	addHotSpotLook(110, 90, 222, 290, &_r01LookShrub);
	_msgPosY = 0;
	_msgPosX = 0;
	addHotSpotLook(35, 19, 114, 244, &_r01LookOutbuildings);
	_msgPosY = 0;
	_msgPosX = 0;
	addHotSpotLook(43, 18, 231, 236, &_r01LookOutbuildings);
	_msgPosY = 0;
	_msgPosX = 0;
	displayExit(35, 19, 114, 244, 0, &_r01LookOutbuildings);
	_msgPosY = 0;
	_msgPosX = 0;
	displayExit(43, 18, 231, 236, 0, &_r01LookOutbuildings);
	setBackgroundHotspot();
}

void CastlxEngine::initRoom02() {
	if (_flags[kStatusLightSwitch]) {
		drawRoomSprite(1);
		drawRoomSprite(2);
		drawRoomSprite(3);
		if (_flags[kFlagTakeMessage_2])
			drawRoomSprite(12);
	}

	if (_flags[kFlagTakeMessage])
		drawRoomSprite(13);

	if (!_flags[kFlagTakeAmChair])
		drawRoomSprite(4);

	if (_flags[kFlagUseRemovableWall])
		drawRoomSprite(0);

	showFrame();
	initRoomCommon();
}

void CastlxEngine::hlHall() {
	// Timed messages
	if (!_flags[kFlagUnkFlag_0] && _int8Counter3 > 1 && !_flags[kFlagEnterHall] && !isMessageDisplayed()) {
		displayInfoMessage(&_r02InfoEnterHall, 100, 25);
		++_flags[kFlagEnterHall];
	}

	if (!_flags[kFlagUnkFlag_0] && _int8Counter3 > 150 && !_flags[kFlagHearMoanings]) {
		displayInfoMessage(&_r02InfoMoanings, 20, 320);
		++_flags[kFlagHearMoanings];
	}

	// Not on the first visit
	if (!_flags[kFlagUnkFlag_0] && _defineArray[2]._value != 1 && _int8Counter3 > 600 && !_flags[kFlagHearGhost] && !isMessageDisplayed()) {
		displayInfoMessage(&_r02InfoGhost, 160, 350);
		++_flags[kFlagHearGhost];
	}

	// Armchair
	if (!_flags[kFlagTakeAmChair]) {
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(73, 31, 150, 253, &_r02LookArmchair);
		_msgPosY = _msgPosX = 0;
		addHotSpotTake(73, 31, 150, 253, &_r02TakeArmchair, &_inventory[1]);
		_flags[kFlagTakeAmChair] |= _r02TakeArmchair._shownCount;
		if (_flags[kFlagTakeAmChair])
			drawRoomSpriteAndShow(10);
	} else if (_flags[kFlagTakeMessage]) {
		// The armchair is under the painting
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(73, 28, 78, 253, &_r02LookArmchair);
		_msgPosY = _msgPosX = 0;
		addHotSpotTake(73, 28, 78, 253, &_r02TakeArmchair, &_inventory[1]);
		if (_r02TakeArmchair._shownCount) {
			drawRoomSpriteAndShow(9);
			_flags[kFlagTakeMessage] = 0;
		}
	}

	// Exits
	_msgPosY = _msgPosX = 0;
	displayExit(4, 320, 0, 396, 0x50, &_r02ExitOutside); // Down arrow
	if (_r02ExitOutside._shownCount) {
		_r02ExitOutside._shownCount = 0;
		leaveHall(1);
		return;
	}

	_msgPosY = _msgPosX = 0;
	displayExit(100, 32, 112, 200, 0x48, &_r02ExitDiningRoom); // Up arrow
	if (_r02ExitDiningRoom._shownCount) {
		_r02ExitDiningRoom._shownCount = 0;
		leaveHall(5);
		return;
	}

	_msgPosY = _msgPosX = 0;
	addHotSpotLook(151, 17, 288, 172, &_r02LookKitchen);
	_msgPosY = _msgPosX = 0;
	displayExit(151, 17, 288, 172, 0x4D, &_r02ExitKitchen); // Right arrow
	if (_r02ExitKitchen._shownCount) {
		_r02ExitKitchen._shownCount = 0;
		leaveHall(3);
		return;
	}

	// Light switch
	if (!_flags[kStatusLightSwitch]) {
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(17, 6, 104, 256, &_r02LookSwitch);
		_msgPosY = _msgPosX = 0;
		addHotSpotUse(17, 6, 104, 256, &_r02UseSwitch);
		if (_r02UseSwitch._shownCount) {
			if (!_flags[kStatusLightSwitch]) {
				unkSoundFct(9);
				_flags[kStatusLightSwitch] = 1;
				drawRoomSprite(1);
				drawRoomSprite(2);
				drawRoomSprite(3);
				if (_flags[kFlagTakeMessage_2])
					drawRoomSprite(12);
				showFrame();
			}
		} else {
			_msgPosY = _msgPosX = 0;
			addHotSpotLook(60, 26, 77, 189, &_r02LookPainting_3);
			_msgPosY = _msgPosX = 0;
			addHotSpotLook(58, 23, 153, 192, &_r02LookPainting_3);
		}
	} else {
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(17, 7, 104, 256, &_r02LookSwitch);
		_msgPosY = _msgPosX = 0;
		addHotSpotUse(17, 7, 104, 256, &_r02UseSwitch_2);
		if (_r02UseSwitch_2._shownCount && _flags[kStatusLightSwitch]) {
			unkSoundFct(9);
			_flags[kStatusLightSwitch] = 0;
			drawRoomSprite(6);
			drawRoomSprite(7);
			drawRoomSpriteAndShow(8);
		}
	}

	// Paintings, and the message stuck behind one of them
	if (_flags[kStatusLightSwitch]) {
		bool lookPaintings = true;
		if (!_flags[kFlagTakeMessage_2]) {
			_msgPosY = _msgPosX = 0;
			addHotSpotLook(6, 6, 96, 192, &_r02LookMessage);
			if (!_flags[kFlagTakeMessage]) {
				_msgPosY = _msgPosX = 0;
				addHotSpotTake(6, 6, 96, 192, &_r02TakeMessage, nullptr);
				_msgPosY = _msgPosX = 0;
				addHotSpotUseObjectOn(60, 26, 77, 189, &_r02UseOnScaffold, &_inventory[1]);
				_msgPosY = _msgPosX = 0;
				addHotSpotUseObjectOn(73, 28, 78, 253, &_r02UseOnScaffold, &_inventory[1]);
				if (_r02UseOnScaffold._shownCount) {
					_flags[kFlagTakeMessage] = 1;
					_inventory[1] = 0;
					drawRoomSpriteAndShow(13);
					lookPaintings = false;
				}
			} else {
				_msgPosY = _msgPosX = 0;
				addHotSpotTake(6, 6, 96, 192, &_r02TakeMessage_2, &_inventory[0x30]);
				_flags[kFlagTakeMessage_2] |= _r02TakeMessage_2._shownCount;
				if (_flags[kFlagTakeMessage_2])
					drawRoomSpriteAndShow(12);
			}
		}

		if (lookPaintings) {
			_msgPosY = _msgPosX = 0;
			addHotSpotLook(60, 26, 77, 189, &_r02LookPainting_2);
			_msgPosY = _msgPosX = 0;
			addHotSpotLook(58, 23, 153, 192, &_r02LookPainting);
		}
	}

	_msgPosY = _msgPosX = 0;
	addHotSpotTake(60, 26, 77, 189, &_r02TakePainting, nullptr);
	_msgPosY = _msgPosX = 0;
	addHotSpotTake(58, 23, 153, 192, &_r02TakePainting, nullptr);
	_msgPosY = _msgPosX = 0;
	addHotSpotLook(95, 24, 273, 66, &_r02LookMaevaPortrait);

	// Basin and its key
	if (!_flags[kFlagTakeKeyInBasin]) {
		if (!_flags[kFlagSeeKeyInBasin]) {
			_msgPosY = _msgPosX = 0;
			addHotSpotLook(26, 10, 208, 205, &_r02LookBasin);
			_flags[kFlagSeeKeyInBasin] |= _r02LookBasin._shownCount;
		}

		if (_flags[kFlagSeeKeyInBasin]) {
			_msgPosY = _msgPosX = 0;
			addHotSpotLook(26, 10, 208, 205, &_r02LookBasin);
			_msgPosY = _msgPosX = 0;
			addHotSpotTake(26, 10, 208, 205, &_r02TakeBasin, &_inventory[0x28]);
			_flags[kFlagTakeKeyInBasin] |= _r02TakeBasin._shownCount;
		}
	}

	_msgPosY = _msgPosX = 0;
	addHotSpotTake(95, 24, 273, 66, &_r02TakeMaevaPortrait, nullptr);

	// Library door
	if (!_flags[kFlagOpenLibraryDoor]) {
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(86, 25, 13, 75, &_r02LookLibraryDoor);
		_msgPosY = _msgPosX = 0;
		addHotSpotUseObjectOn(86, 25, 13, 75, &_r02UseOnLibraryDoor, &_inventory[0x28]);
		if (_r02UseOnLibraryDoor._shownCount) {
			unkSoundFct(3);
			++_flags[kFlagOpenLibraryDoor];
			_inventory[0x28] = 0;
		}
	} else {
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(86, 25, 13, 75, &_r02UseOnLibraryDoor);
		_msgPosY = _msgPosX = 0;
		displayExit(86, 25, 13, 75, 0x02, &_r02ExitLibraryDoor); // 1
		if (_r02ExitLibraryDoor._shownCount) {
			_r02ExitLibraryDoor._shownCount = 0;
			leaveHall(8);
			return;
		}
	}

	// Upstairs doors
	_msgPosY = _msgPosX = 0;
	addHotSpotUseObjectOn(81, 24, 66, 83, &_r02UseOnDoor, &_inventory[0x28]);
	_msgPosY = _msgPosX = 0;
	addHotSpotUseObjectOn(75, 22, 115, 92, &_r02UseOnDoor, &_inventory[0x28]);
	_msgPosY = _msgPosX = 0;
	addHotSpotUseObjectOn(73, 22, 156, 99, &_r02UseOnDoor, &_inventory[0x28]);
	_msgPosY = _msgPosX = 0;
	addHotSpotUseObjectOn(71, 20, 193, 101, &_r02UseOnDoor, &_inventory[0x28]);
	_msgPosY = _msgPosX = 0;
	addHotSpotLook(81, 24, 66, 83, &_r02LookMaevaRoomDoor);
	_msgPosY = _msgPosX = 0;
	addHotSpotLook(73, 22, 156, 99, &_r02LookBedroomDoor);
	_msgPosY = _msgPosX = 0;
	addHotSpotLook(71, 20, 193, 101, &_r02LookBedroomDoor);

	_msgPosY = _msgPosX = 0;
	displayExit(81, 24, 66, 83, 0x03, &_r02ExitMaevaRoomDoor); // 2
	if (_r02ExitMaevaRoomDoor._shownCount) {
		_r02ExitMaevaRoomDoor._shownCount = 0;
		leaveHall(9);
		return;
	}

	_msgPosY = _msgPosX = 0;
	displayExit(73, 22, 156, 99, 0x05, &_r02ExitBedroomDoor); // 4
	if (_r02ExitBedroomDoor._shownCount) {
		_r02ExitBedroomDoor._shownCount = 0;
		leaveHall(11);
		return;
	}

	_msgPosY = _msgPosX = 0;
	displayExit(71, 20, 193, 101, 0x06, &_r02ExitBedroomDoor_2); // 5
	if (_r02ExitBedroomDoor_2._shownCount) {
		_r02ExitBedroomDoor_2._shownCount = 0;
		leaveHall(12);
		return;
	}

	// Bathroom door
	if (!_flags[kFlagOpenBathRoom]) {
		_msgPosY = _msgPosX = 0;
		displayExit(75, 22, 115, 92, 0x04, &_r02LookBathroomDoor); // 3
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(75, 22, 115, 92, &_r02LookBathroomDoor);
		_msgPosY = _msgPosX = 0;
		addHotSpotUseObjectOn(75, 22, 115, 92, &_r02UseOnBathroomDoor, &_inventory[0x3B]);
		if (_r02UseOnBathroomDoor._shownCount) {
			unkSoundFct(12);
			++_flags[kFlagOpenBathRoom];
		}
	} else {
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(75, 22, 115, 92, &_r02LookBathroomDoor_2);
		_msgPosY = _msgPosX = 0;
		displayExit(75, 22, 115, 92, 0x04, &_r02ExitBathroomDoor); // 3
		if (_r02ExitBathroomDoor._shownCount) {
			_r02ExitBathroomDoor._shownCount = 0;
			leaveHall(10);
			return;
		}
	}

	// Chandelier: the third look is fatal
	if (!_flags[kFlagLookChandelier]) {
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(176, 78, 201, 0, &_r02LookChandelier);
		_flags[kFlagLookChandelier] |= _r02LookChandelier._shownCount;
	}

	if (!_flags[kFlagLookChandelier_2]) {
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(176, 78, 201, 0, &_r02LookChandelier_2);
		_flags[kFlagLookChandelier_2] |= _r02LookChandelier_2._shownCount;
	}

	_msgPosY = _msgPosX = 0;
	addHotSpotLook(176, 78, 201, 0, &_r02LookChandelier_3);
	if (_r02LookChandelier_3._shownCount) {
		gameOver();
		return;
	}

	_msgPosY = _msgPosX = 0;
	addHotSpotTake(176, 78, 201, 0, &_r02TakeChandelier, nullptr);

	// Stairs
	_msgPosY = _msgPosX = 0;
	addHotSpotLook(86, 42, 0, 242, &_r02LookStairs);
	_msgPosY = _msgPosX = 0;
	addHotSpotLook(73, 45, 219, 245, &_r02LookStairs);
	_msgPosY = _msgPosX = 0;
	displayExit(86, 42, 0, 242, 0, &_r02ExitStairs);
	_msgPosY = _msgPosX = 0;
	displayExit(73, 45, 219, 245, 0, &_r02ExitStairs);

	if (!_flags[kFlagUnknownUseObject2])
		return;

	// Hidden wall and the urn
	if (!_flags[kFlagUseRemovableWall]) {
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(39, 32, 17, 174, &_r02LookWall);
		_msgPosY = _msgPosX = 0;
		addHotSpotUse(39, 32, 17, 174, &_r02UseWall);
		_flags[kFlagUseRemovableWall] |= _r02UseWall._shownCount;
		if (!_flags[kFlagUseRemovableWall])
			return;

		drawRoomSpriteAndShow(0);
	}

	_msgPosY = _msgPosX = 0;
	addHotSpotLook(14, 8, 27, 188, &_r02LookUrn);
	_msgPosY = _msgPosX = 0;
	addHotSpotLook(22, 19, 22, 182, &_r02LookRecess);

	// At least 2 of the 3 message parts
	if (_flags[kFlagTakeMessage_2] + _flags[kFlagGetMessageFragment] + _flags[kFlagGetParchment] < 2)
		return;

	// The potion ingredients
	if (!_inventory[0x17] || !_flags[kFlagGetMissingRecipePage] || !_inventory[4] || !_inventory[0x21] || !_inventory[0] || !_inventory[2]) {
		_msgPosY = _msgPosX = 0;
		addHotSpotUseObjectOn(14, 8, 27, 188, &_r02UseOnUrn, &_inventory[0]);
		_msgPosY = _msgPosX = 0;
		addHotSpotUseObjectOn(14, 8, 27, 188, &_r02UseOnUrn, &_inventory[4]);
		_msgPosY = _msgPosX = 0;
		addHotSpotUseObjectOn(14, 8, 27, 188, &_r02UseOnUrn, &_inventory[0x17]);
		// The original passes a wrong pointer instead of _inventory[2] here, so this hotspot never triggers
		_msgPosY = _msgPosX = 0;
		addHotSpotUseObjectOn(14, 8, 27, 188, &_r02UseOnUrn, &_inventory[0x21]);
		return;
	}

	if (!_flags[kFlagUseLiquorOnUrn]) {
		_msgPosY = _msgPosX = 0;
		addHotSpotUseObjectOn(14, 8, 27, 188, &_r02UseOnUrn_2, &_inventory[0]);
		_msgPosY = _msgPosX = 0;
		addHotSpotUseObjectOn(14, 8, 27, 188, &_r02UseOnUrn_2, &_inventory[4]);
		_msgPosY = _msgPosX = 0;
		addHotSpotUseObjectOn(14, 8, 27, 188, &_r02UseOnUrn_2, &_inventory[0x17]);
		_msgPosY = _msgPosX = 0;
		addHotSpotUseObjectOn(14, 8, 27, 188, &_r02UseOnUrn_2, &_inventory[2]);
		_msgPosY = _msgPosX = 0;
		addHotSpotUseObjectOn(14, 8, 27, 188, &_r02UseOnUrn_2, &_inventory[0x21]);
		_flags[kFlagUseLiquorOnUrn] |= _r02UseOnUrn_2._shownCount;
		if (!_flags[kFlagUseLiquorOnUrn])
			return;

		if (!drinkPotion())
			return;
	}

	// The incantation, with an object that belonged to Maeva
	static const int familiarObjects[] = { 0x0E, 0x12, 0x33, 0x3D, 0x29 };
	for (int i = 0; i < ARRAYSIZE(familiarObjects); ++i) {
		_msgPosY = _msgPosX = 0;
		addHotSpotUseObjectOn(14, 8, 27, 188, &_r02UseOnUrn_3, &_inventory[familiarObjects[i]]);
	}

	if (_r02UseOnUrn_3._shownCount)
		endGame();
}

/**
 * @brief The potion is drunk at the urn: the spirit travels to Maeva
 * @return false if no object of Maeva is carried: the game is over
 */
bool CastlxEngine::drinkPotion() {
	eraseAllMessages();
	displayInfoMessage(&_r02InfoPotion, 60, 130);
	waitSlowTicks(100);
	waitRetrace();
	eraseAllMessages();

	memcpy(_savedPalette, _unkPalette2, 768);
	setNegativeGrayPalette();
	memcpy(_unkPalette, _unkPalette2, 768);
	_blendingCol1[0] = _blendingCol1[1] = _blendingCol1[2] = 200;
	createTransparencyMapping();
	displayInfoMessage(&_r02InfoPotion, 60, 130);
	waitForClick();

	displayInfoMessage(&_r02InfoSpiritJourney, 86, 200);
	waitSlowTicks(30);
	eraseAllMessages();
	waitRetrace();
	opAFFSPRITEF(11, 0, 0, 0);
	waitRetrace();

	// TODO: the original also switches to two other palettes here, not identified yet
	switchSurfaceBuffers();
	waitSlowTicks(8);
	waitRetrace();
	switchSurfaceBuffers();
	waitRetrace();
	opCOPYVF(0, 0, 400, 320);
	displayInfoMessage(&_r02InfoSpiritJourney, 86, 200);

	if (_inventory[0x0E] || _inventory[0x33] || _inventory[0x12] || _inventory[0x3D] || _inventory[0x29])
		return true;

	waitForClick();
	memcpy(_unkPalette2, _savedPalette, 768);
	_blendingCol1[0] = _blendingCol1[1] = _blendingCol1[2] = 110;
	createTransparencyMapping();
	displayInfoMessage(&_r02InfoMaevaHorrified, 70, 70);
	gameOver();
	return false;
}

/**
 * @brief The incantation succeeds: final messages, then back to the start
 */
void CastlxEngine::endGame() {
	eraseAllMessages();
	displayInfoMessage(&_r02InfoDissociation, 50, 70);
	waitForClick();
	displayInfoMessage(&_r02InfoAwakening, 76, 240);
	waitForClick();
	// TODO: the original switches to another palette here, not identified yet
	waitRetrace();
	drawRoomSpriteAndShow(11);
	_blendingCol1[0] = _blendingCol1[1] = _blendingCol1[2] = 110;
	createTransparencyMapping();
	displayInfoMessage(&_r02InfoCongratulations, 86, 352);
	handleExitRoom();
	unkSoundFct(1);
	waitForClick();
	displayInfoMessage(&_r02InfoCopyright, 86, 356);
	waitForClick();
	cleanEvents();
	waitForInput();
	handleExitRoom();

	resetGameState();
	goRoom(0);
}

/**
 * @brief Leave the hall to another room. Out of the house and the kitchen, the ghost's lamentations make you faint first
 */
void CastlxEngine::leaveHall(int room) {
	if (_flags[kFlagUseLiquorOnUrn]) {
		eraseAllMessages();
		displayInfoMessage(&_r02InfoNoExit, 90, 200);
		return;
	}

	if (_flags[kFlagUnkFlag]) {
		goRoom(room);
		return;
	}

	eraseAllMessages();
	if (room == 1 || room == 3 || _flags[kFlagUnkFlag_0]) {
		goRoom(room);
		return;
	}

	int16 msgY, msgX;
	pickMessagePosition(_r02InfoLamentations._width, msgY, msgX);
	displayInfoMessage(&_r02InfoLamentations, msgX, msgY);
	_r02InfoLamentations._shownCount = 0;
	cleanEvents();
	waitForInput();
	cleanEvents();

	_paletteFctStart = 0;
	_paletteFctCounter = 256;
	for (int level = 256; level; level -= 4) {
		fadePaletteStep(level);
		waitSlowTicks(2);
	}

	eraseAllMessages();
	displayInfoMessage(&_r02InfoWakeUp, 56, 180);
	for (int level = 4; level != 260; level += 4) {
		setScaledPalette(_unkPalette, level);
		waitSlowTicks(2);
	}

	waitForClick();
	cleanEvents();
}

/**
 * @brief The palette fades to red and grey, then the game restarts
 */
void CastlxEngine::gameOver() {
	unkSoundFct(15);
	fadeToRedPalette();
	waitForClick();
	resetGameState();
	// TODO: the original melts the screen here, with two alternating effects
	fillRect(_surfaceF, 0, 0, 400, 320, 0);
	opCOPYFV(0, 0, 400, 320);
	waitSlowTicks(30);
	goRoom(0);
}

/**
 * @brief Clear the game flags, the inventory, the trash bin and the script variables
 */
void CastlxEngine::resetGameState() {
	memset(_flags, 0, sizeof(_flags));
	memset(_inventory, 0, sizeof(_inventory));
	memset(_trashbin, 0, sizeof(_trashbin));
	++_inventory[0x26];
	for (int i = 0; i < 16; ++i)
		_defineArray[i]._value = 0;
}

void CastlxEngine::hlKitchen() {
	if (_kitchenDrawerOpen) {
		hlKitchenDrawer();
		return;
	}

	if (!_flags[kFlagSmellKitchen] && _int8Counter3 > 5 && !isMessageDisplayed()) {
		displayInfoMessage(&_r03InfoSmell, 60, 120);
		++_flags[kFlagSmellKitchen];
	}

	// Hatch to the cellar
	bool hatchUsed = false;
	_msgPosY = _msgPosX = 0;
	addHotSpotLook(70, 46, 274, 251, &_r03LookHatch);
	_flags[kFlagLookHatch] |= _r03LookHatch._shownCount;
	if (_flags[kFlagLookHatch]) {
		if (!_flags[kFlagUseCellarStairs]) {
			_msgPosY = _msgPosX = 0;
			addHotSpotUse(70, 46, 274, 251, &_r03UseHatch);
			_flags[kFlagUseCellarStairs] |= _r03UseHatch._shownCount;
			if (_flags[kFlagUseCellarStairs]) {
				unkSoundFct(3);
				drawRoomSpriteAndShow(3);
				hatchUsed = true;
			}
		} else {
			_msgPosY = _msgPosX = 0;
			displayExit(53, 44, 276, 254, 0x50, &_r03ExitCellar); // Down arrow
			if (_r03ExitCellar._shownCount) {
				_r03ExitCellar._shownCount = 0;
				goRoom(4);
				return;
			}
		}
	}

	if (!hatchUsed) {
		_msgPosY = _msgPosX = 0;
		displayExit(53, 44, 276, 254, 0, &_r03ExitHatch);
	}

	_msgPosY = _msgPosX = 0;
	addHotSpotLook(36, 90, 0, 201, &_r03LookSink);
	_msgPosY = _msgPosX = 0;
	addHotSpotLook(21, 57, 85, 180, &_r03LookStove);

	// Window: lighting a match with the window closed is fatal
	if (!_flags[kFlagOpenWindow]) {
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(89, 55, 188, 0, &_r03LookWindow);
		_msgPosY = _msgPosX = 0;
		addHotSpotUse(89, 55, 188, 0, &_r03UseWindow);
		_flags[kFlagOpenWindow] |= _r03UseWindow._shownCount;
		if (_flags[kFlagOpenWindow])
			unkSoundFct(3);

		_msgPosY = _msgPosX = 0;
		addHotSpotUseObjectOn(24, 64, 82, 180, &_r03UseOnStove, &_inventory[0x18]);
		if (_r03UseOnStove._shownCount) {
			gameOver();
			return;
		}
	}

	_msgPosY = _msgPosX = 0;
	addHotSpotUseObjectOn(24, 64, 82, 180, &_r03UseOnStove_2, &_inventory[0x18]);

	// Hood: switching it on blows a paper onto the grid
	if (!_flags[kStatusKitchenHood]) {
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(64, 80, 64, 14, &_r03LookHood);
		_msgPosY = 200;
		_msgPosX = 96;
		addHotSpotUse(64, 80, 64, 14, &_r03UseHood);
		_flags[kStatusKitchenHood] |= _r03UseHood._shownCount;
		if (_flags[kStatusKitchenHood]) {
			drawRoomSpriteAndShow(1);
			cleanEvents();
			waitMessageOrInput();
			eraseAllMessages();
			displayInfoMessage(&_r03InfoBut, 142, 200);
			waitMessageOrInput();
			eraseAllMessages();
			displayInfoMessage(&_r03InfoObjectOnGrid, 94, 200);
			waitMessageOrInput();
			eraseAllMessages();
		}
	}

	if (!_flags[kFlagTakeCookingBookPage]) {
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(16, 18, 111, 65, &_r03LookObject);
		_msgPosY = _msgPosX = 0;
		addHotSpotTake(16, 18, 111, 65, &_r03TakeObject, nullptr);
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(10, 70, 68, 66, &_r03LookGrid);
	}

	_msgPosY = _msgPosX = 0;
	addHotSpotLook(65, 55, 218, 161, &_r03LookPlant);

	if (!_flags[kFlagTakeMarmite]) {
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(44, 38, 8, 0, &_r03LookPot);
		_msgPosY = _msgPosX = 0;
		addHotSpotTake(44, 38, 8, 0, &_r03TakePot, &_inventory[2]);
		_flags[kFlagTakeMarmite] |= _r03TakePot._shownCount;
		if (_flags[kFlagTakeMarmite])
			drawRoomSpriteAndShow(9);
	}

	// Pans: the recipe needs the cooking book, then the ginger
	if (!_flags[kFlagSoupComplete]) {
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(29, 28, 142, 101, &_r03LookPans);
		_msgPosY = _msgPosX = 0;
		if (!_flags[kFlagMissingGinger]) {
			addHotSpotUseObjectOn(29, 28, 142, 101, &_r03UseOnPans, &_inventory[0x17]);
			_flags[kFlagMissingGinger] |= _r03UseOnPans._shownCount;
		} else {
			addHotSpotUseObjectOn(29, 28, 142, 101, &_r03UseOnPans_2, &_inventory[0]);
			_flags[kFlagSoupComplete] |= _r03UseOnPans_2._shownCount;
		}
	} else {
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(29, 28, 142, 101, &_r03LookPans_2);
	}

	// Drawer
	_msgPosY = _msgPosX = 0;
	addHotSpotLook(16, 27, 101, 209, &_r03LookDrawer);
	bool drawerSearched = _flags[kStatusKitchenDrawerDescription] != 0;
	if (!drawerSearched) {
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(16, 23, 128, 200, &_r03LookDrawer_2);
		_flags[kFlagSearchDrawer] |= _r03LookDrawer_2._shownCount;
		drawerSearched = _flags[kFlagSearchDrawer] != 0;
	}

	if (drawerSearched) {
		_msgPosY = _msgPosX = 0;
		addHotSpotUse(16, 23, 128, 200, &_r03UseDrawer);
		if (_r03UseDrawer._shownCount) {
			unkSoundFct(14);
			eraseAllMessages();
			++_kitchenDrawerOpen;
			drawKitchenDrawer();
			hlKitchenDrawer();
			return;
		}
	}

	_msgPosY = _msgPosX = 0;
	displayExit(180, 10, 309, 37, 0x4D, &_r03ExitHall); // Right arrow
	if (_r03ExitHall._shownCount) {
		_r03ExitHall._shownCount = 0;
		goRoom(2);
		return;
	}

	// Grid: any of two objects removes it
	if (!_flags[kFlagTakeCookingBookPage] && _flags[kStatusKitchenHood]) {
		_msgPosY = _msgPosX = 0;
		addHotSpotUseObjectOn(64, 80, 64, 14, &_r03UseOnGrid, &_inventory[0x34]);
		_msgPosY = _msgPosX = 0;
		addHotSpotUseObjectOn(64, 80, 64, 14, &_r03UseOnGrid, &_inventory[0x16]);
		_flags[kFlagTakeCookingBookPage] |= _r03UseOnGrid._shownCount;
		if (_flags[kFlagTakeCookingBookPage]) {
			unkSoundFct(9);
			_inventory[4] = 1;
			drawRoomSpriteAndShow(8);
		}
	}

	// Trash bin: examine it to get objects back, use an object on it to throw it away
	_msgPosY = _msgPosX = 0;
	addHotSpotLook(55, 25, 102, 227, &_r03LookTrashBin);
	if (_r03LookTrashBin._shownCount) {
		_r03LookTrashBin._shownCount = 0;
		unkSoundFct(10);
		handleTrashBin();
	}

	if (_selectedObjectFlags && !(_selectedObjectId & 0x80)) {
		_anyObjectSlot = 1;
		_msgPosY = 196;
		_msgPosX = 40;
		if (countTrashBinObjects() == 40) {
			addHotSpotUseObjectOn(55, 25, 102, 227, &_r03UseOnTrashBin_2, &_anyObjectSlot);
		} else {
			int object = _selectedObjectId & 0xFF;
			addHotSpotUseObjectOn(55, 25, 102, 227, &_r03UseOnTrashBin, &_anyObjectSlot);
			if (_r03UseOnTrashBin._shownCount) {
				_inventory[object] = 0;
				_trashbin[object] = 1;
				_selectedObjectId = -1;
			}
		}
	}

	setBackgroundHotspot();
}

/**
 * @brief Kitchen with the drawer open: only the book and the corkscrew are active, a click elsewhere closes it
 */
void CastlxEngine::hlKitchenDrawer() {
	_flags[kStatusKitchenDrawerDescription] = 1;

	if (!_flags[kFlagTakeCookingBook]) {
		_msgPosY = 300;
		_msgPosX = 100;
		addHotSpotLook(35, 36, 109, 184, &_r03LookBook);
		_msgPosY = 300;
		_msgPosX = 85;
		addHotSpotTake(35, 36, 109, 184, &_r03TakeBook, &_inventory[0x17]);
		_flags[kFlagTakeCookingBook] |= _r03TakeBook._shownCount;
		if (_flags[kFlagTakeCookingBook])
			drawKitchenDrawer();
	}

	if (!_flags[kFlagTakeCorkscrew]) {
		_msgPosY = 300;
		_msgPosX = 85;
		addHotSpotLook(37, 33, 171, 154, &_r03LookCorkscrew);
		_msgPosY = 300;
		_msgPosX = 85;
		addHotSpotTake(37, 33, 171, 154, &_r03TakeCorkscrew, &_inventory[0x16]);
		_flags[kFlagTakeCorkscrew] |= _r03TakeCorkscrew._shownCount;
		if (_flags[kFlagTakeCorkscrew])
			drawKitchenDrawer();
	}

	if (!(_selectedObjectFlags & 0x80) && _flagEnableHotspots && checkHotspot(400, 320, 0, 0)) {
		eraseAllMessages();
		unkSoundFct(14);
		drawRoomSpriteAndShow(10);
		_kitchenDrawerOpen = 0;
	}

	setBackgroundHotspot();
}

/**
 * @brief Open drawer, with the objects still in it
 */
void CastlxEngine::drawKitchenDrawer() {
	if (_flags[kFlagTakeCookingBook])
		drawRoomSpriteAndShow(_flags[kFlagTakeCorkscrew] ? 7 : 6);
	else
		drawRoomSpriteAndShow(_flags[kFlagTakeCorkscrew] ? 5 : 4);
}

/**
 * @brief Wait until the displayed messages expire, or a key or a mouse button is pressed
 */
void CastlxEngine::waitMessageOrInput() {
	while (!shouldQuit()) {
		waitRetrace();
		resetDisplayStringList();
		if (!isMessageDisplayed())
			break;
		opREADMOUSE(nullptr);
		if (_keycode || _mouseButtonStatus)
			break;
	}
	cleanEvents();
}

static const int kTrashBinSlots = 40;

/**
 * @brief Trash bin screen, over the darkened room: click an object to take it back or examine it. Right click or space to leave
 */
void CastlxEngine::handleTrashBin() {
	if (!countTrashBinObjects()) {
		eraseAllMessages();
		displayInfoMessage(&_r03InfoTrashBinEmpty, 110, 195);
		return;
	}

	_paletteFctStart = 0;
	_paletteFctCounter = 219;
	setScaledPalette(_unkPalette, 0x80);
	waitRetrace();
	eraseAllMessages();
	_selectedObjectFlags = 0;
	loadInventorySprites();
	drawTrashBinObjects();
	switchSurfaceBuffers();
	opCOPYVB(0, 0, 400, 320);
	cleanEvents();

	int object = -1;
	while (!shouldQuit()) {
		waitRetrace();
		int clicked = getTrashBinObjectAtMouse();
		if (clicked) {
			object = clicked - 1;
			_hotspotName = kObjectNames[object];
			_actionMenuMode = 2;
			displayMouseText(nullptr);
			_actionMenuMode = 0;
			break;
		}

		// Right button or space
		if (_mouseButtonStatus & 2)
			break;
		if (_keyPressed[0x39]) {
			_mouseButtonStatus = 2;
			break;
		}
	}

	int buttons = _mouseButtonStatus;
	cleanEvents();
	blackOutPalette();
	opCOPYFB(0, 0, 400, 320);
	opCOPYFV(0, 0, 400, 320);
	unloadInventorySprites();
	_paletteFctStart = 0;
	_paletteFctCounter = 256;
	setPaletteFrom(_unkPalette);

	if (!(buttons & 2) && object != -1) {
		if (_messageType == 0) { // PRENDRE
			cleanEvents();
			waitRetrace();
			opCOPYFB(130, 0, 140, 320);
			opCOPYFV(130, 0, 140, 320);
			if (countInventoryObjects() < 15) {
				_trashbin[object] = 0;
				_inventory[object] = 1;
			} else {
				displayInfoMessage(&_txtTooManyObjects, 60, 190);
			}
		} else {
			examineInventoryObject(object);
		}
	}

	_mouseButtonStatus = 0;
	_flagEnableHotspots = 0;
}

/**
 * @brief Draw the objects of the trash bin on F, in 5 rows of 8
 */
void CastlxEngine::drawTrashBinObjects() {
	int slot = 0;
	for (int i = 0; i < ARRAYSIZE(_trashbin) && slot < kTrashBinSlots; ++i) {
		if (!_trashbin[i])
			continue;

		_blitOpaqueOnce = 1;
		opAFFSPRITEF(0x15 + i, 2, 4 + 40 * (slot % 8), 8 + 80 * (slot / 8));
		++slot;
	}
}

/**
 * @brief Trash bin object under a left click
 * @return Object index + 1, or 0
 */
int CastlxEngine::getTrashBinObjectAtMouse() {
	if (!(_mouseButtonStatus & 1))
		return 0;

	int slot = 0;
	for (int i = 0; i < ARRAYSIZE(_trashbin); ++i) {
		if (!_trashbin[i])
			continue;

		int16 y = 8 + 80 * (slot / 8) + 8;
		int16 x = 4 + 40 * (slot % 8) + 4;
		if (_mousePosY >= y && _mousePosY < y + 64 && _mousePosX >= x && _mousePosX < x + 32) {
			cleanEvents();
			return i + 1;
		}
		++slot;
	}
	return 0;
}

int CastlxEngine::countTrashBinObjects() const {
	int count = 0;
	for (int i = 0; i < ARRAYSIZE(_trashbin); ++i) {
		if (_trashbin[i])
			++count;
	}
	return count;
}
void CastlxEngine::hlCellar() {
	if (!(_cellarLightLevel & 0x8000)) {
		cellarLightStep();
		return;
	}

	// Once the light is on, the ghost appears at the first click, or when the lever message is gone
	if (!_flags[kFlagUnkFlag] && _flags[kFlagUnkFlag_0]) {
		bool hit = !(_selectedObjectFlags & 0x80) && _flagEnableHotspots && checkHotspot(400, 320, 0, 0);
		if (hit || !_r04UseElectricBox._shownCount) {
			cellarGhostMission(false);
			setBackgroundHotspot();
			return;
		}
	}

	_msgPosY = _msgPosX = 0;
	displayExit(330, 13, 305, 35, 0x4D, &_r04ExitKitchen); // Right arrow
	if (_r04ExitKitchen._shownCount) {
		_r04ExitKitchen._shownCount = 0;
		goRoom(3);
		return;
	}

	// Circuit breaker of the attic and the living room, in _Passage13
	if (_flags[kStatusElectricLever]) {
		if (_flags[kFlagLookCircuitBreaker]) {
			_msgPosY = _msgPosX = 0;
			addHotSpotUse(32, 27, 89, 213, _defineArray[13]._value ? &_r04UseLever_2 : &_r04UseLever);
		}

		_msgPosY = _msgPosX = 0;
		addHotSpotLook(32, 27, 89, 213, &_r04LookPillar_3);
		_flags[kFlagLookCircuitBreaker] |= _r04LookPillar_3._shownCount;
		if (_r04UseLever._shownCount || _r04UseLever_2._shownCount) {
			unkSoundFct(7);
			_defineArray[13]._value = (_defineArray[13]._value + 1) & 1;
			waitForClick();
			cleanEvents();
		}
	}

	_msgPosY = _msgPosX = 0;
	addHotSpotLook(223, 26, 88, 137, &_r04LookPillar);

	// First visit, in the dark. The message has its own duration
	if (_defineArray[4]._value == 1 && _int8Counter3 > 150 && !_flags[kFlagUnkFlag_1] && !_r04InfoDark._shownCount) {
		++_flags[kFlagUnkFlag_1];
		++_r04InfoDark._shownCount;
		_r04InfoDark._expiry = _int8Counter3 + 300;
		if (setDisplayStringQueue(_r04InfoDark._shownCount, 56, 350, _r04InfoDark._detail, &_r04InfoDark))
			showMessage(_r04InfoDark._width, _r04InfoDark._detail, 56, 350);
	}

	if (!_flags[kStatusElectricLever] && !_flags[kFlagTakeLadder]) {
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(124, 27, 106, 101, &_r04LookLadder);
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(122, 24, 117, 224, &_r04LookLadder);
		_flags[kFlagLookLadder] |= _r04LookLadder._shownCount;
		_msgPosY = _msgPosX = 0;
		addHotSpotTake(124, 27, 106, 101, &_r04TakeLadder, nullptr);
		_msgPosY = _msgPosX = 0;
		addHotSpotTake(122, 24, 117, 224, &_r04TakeLadder, nullptr);
	}

	if (!_flags[kStatusElectricLever]) {
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(180, 78, 0, 116, &_r04LookBottle);
		_msgPosY = _msgPosX = 0;
		addHotSpotTake(180, 78, 0, 116, &_r04LookBottle, nullptr);
	}

	// Electric box: examine the pillar, then the box, then use the lever
	if (!_flags[kFlagLookElectricBox]) {
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(32, 12, 233, 229, &_r04LookPillar_2);
		if (_r04LookPillar_2._shownCount)
			++_flags[kFlagLookElectricBox];
	} else {
		if (_flags[kFlagLookElectricBox_2]) {
			_msgPosY = _msgPosX = 0;
			addHotSpotUse(32, 12, 233, 229, &_r04UseElectricBox);
			if (_r04UseElectricBox._shownCount) {
				unkSoundFct(7);
				_flags[kStatusElectricLever] = (_flags[kStatusElectricLever] + 1) & 1;
				if (!_flags[kStatusElectricLever]) {
					drawRoomSpriteAndShow(1);
					fadeCellarLight(30);
				} else {
					drawRoomSpriteAndShow(2);
					_flags[kFlagUnkFlag_0] = 1;
					fadeCellarLight(256);
				}
			}
		}

		_msgPosY = _msgPosX = 0;
		addHotSpotLook(32, 12, 233, 229, &_r04LookElectricBox);
		if (_r04LookElectricBox._shownCount)
			_flags[kFlagLookElectricBox_2] = 1;
	}

	_msgPosY = _msgPosX = 0;
	addHotSpotLook(223, 30, 224, 137, &_r04LookPillar);
	if (!_flags[kStatusElectricLever]) {
		setBackgroundHotspot();
		return;
	}

	// The ghost's aura replays its request
	if (_flags[kFlagUnkFlag_0]) {
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(24, 14, 162, 236, &_r04LookGhostAura);
		_msgPosY = _msgPosX = 0;
		displayExit(24, 14, 162, 236, 0, &_txtCannotGo);
		if (_r04LookGhostAura._shownCount) {
			_r04LookGhostAura._shownCount = 0;
			eraseAllMessages();
			drawRoomSpriteAndShow(8);
			cellarGhostMission(true);
		}
	}

	if (!_flags[kFlagTakeLadder]) {
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(124, 27, 106, 101, &_r04LookLadder);
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(122, 24, 117, 224, &_r04LookLadder);
		_flags[kFlagLookLadder] |= _r04LookLadder._shownCount;
		_msgPosY = 50;
		_msgPosX = 160;
		addHotSpotTake(124, 27, 106, 101, &_r04TakeLadder_2, &_inventory[5]);
		_msgPosY = 50;
		_msgPosX = 160;
		addHotSpotTake(122, 24, 117, 224, &_r04TakeLadder_2, &_inventory[5]);
		_flags[kFlagTakeLadder] |= _r04TakeLadder_2._shownCount;
		if (_flags[kFlagTakeLadder]) {
			unkSoundFct(3);
			drawRoomSpriteAndShow(5);
		}
	}

	_msgPosY = _msgPosX = 0;
	addHotSpotLook(223, 30, 224, 137, &_r04LookPillar);

	// Bottles on the high shelf: the ladder makes them reachable
	bool reachable = _flags[kFlagReachableBottles] != 0;
	if (!reachable) {
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(28, 33, 44, 160, &_r04LookBottles_4);
		_msgPosY = _msgPosX = 0;
		addHotSpotUseObjectOn(28, 33, 44, 160, &_r04UseOnBottles, &_inventory[5]);
		_flags[kFlagReachableBottles] |= _r04UseOnBottles._shownCount;
		reachable = _flags[kFlagReachableBottles] != 0;
	}

	if (reachable) {
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(28, 16, 44, 160, &_r04LookBottles_5);
		if (!_flags[kFlagTakeBottle]) {
			_msgPosY = _msgPosX = 0;
			addHotSpotLook(28, 16, 60, 160, &_r04LookBottles_6);
			_msgPosY = _msgPosX = 0;
			addHotSpotTake(28, 16, 60, 160, &_r04TakeBottle_3, &_inventory[0x21]);
			_flags[kFlagTakeBottle] |= _r04TakeBottle_3._shownCount;
		}
	}

	_msgPosY = _msgPosX = 0;
	addHotSpotLook(28, 16, 60, 160, &_r04LookBottles_5);

	// Close-up on a bottle
	_msgPosY = 22;
	_msgPosX = 102;
	addHotSpotLook(47, 35, 8, 181, &_r04LookBottles);
	if (_r04LookBottles._shownCount) {
		drawRoomSpriteAndShow(11);
		waitForClick();
		drawRoomSprite(12);
		if (_flags[kFlagUnkFlag_0])
			drawRoomSprite(7);
		if (!_flags[kFlagTakeLadder])
			drawRoomSprite(0);
		if (_flags[kFlagCleanEngravedText])
			drawRoomSprite(4);
		showFrame();
		cleanEvents();
	}

	// Dirty bottle with a photograph inside
	if (!_flags[kFlagUseOnBottle]) {
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(44, 29, 43, 225, &_r04LookBottles_2);
		_msgPosY = _msgPosX = 0;
		addHotSpotTake(44, 29, 43, 225, &_r04TakeBottle, nullptr);
		_msgPosY = 120;
		_msgPosX = 30;
		addHotSpotUseObjectOn(44, 29, 43, 225, &_r04UseOnBottle, &_inventory[0x12]);
		_msgPosY = 120;
		_msgPosX = 30;
		addHotSpotUseObjectOn(44, 29, 43, 225, &_r04UseOnBottle, &_inventory[0x3A]);
		_msgPosY = 120;
		_msgPosX = 30;
		addHotSpotUseObjectOn(44, 29, 43, 225, &_r04UseOnBottle, &_inventory[0x33]);
		_flags[kFlagUseOnBottle] |= _r04UseOnBottle._shownCount;
	} else if (!_flags[kFlagLookPicture]) {
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(44, 29, 43, 225, &_r04LookBottle_2);
		_msgPosY = _msgPosX = 0;
		addHotSpotTake(44, 29, 43, 225, &_r04TakeBottle_2, nullptr);
		_msgPosY = 120;
		_msgPosX = 30;
		addHotSpotUseObjectOn(44, 29, 43, 225, &_r04UseOnBottle_2, &_inventory[0x16]);
		_flags[kFlagLookPicture] |= _r04UseOnBottle_2._shownCount;
		if (_flags[kFlagLookPicture]) {
			_inventory[6] = 1;
			drawRoomSpriteAndShow(9);
			waitForClick();
			drawRoomSpriteAndShow(10);
			displayInfoMessage(&_r04InfoPhotoCrumbles, 80, 180);
			cleanEvents();
		}
	} else {
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(44, 29, 43, 225, &_r04LookBottles_3);
	}

	_msgPosY = _msgPosX = 0;
	addHotSpotLook(80, 39, 150, 200, &_r04LookRoom);
	_msgPosY = _msgPosX = 0;
	displayExit(80, 39, 150, 200, 0x48, &_r04ExitRoom); // Up arrow

	// Engraved text on the floor: dust it off, then translate it
	bool cleaned = _flags[kFlagCleanEngravedText] != 0;
	if (!cleaned) {
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(101, 93, 124, 299, &_r04LookFloor);
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(38, 240, 81, 362, &_r04LookFloor);
		if (_r04LookFloor._shownCount)
			_flags[kFlagFindEngravedText] = 1;

		if (_flags[kFlagFindEngravedText]) {
			static const int kDustingObjects[] = { 0x3A, 0x33, 0x12 };
			for (int i = 0; i < ARRAYSIZE(kDustingObjects); ++i) {
				_msgPosY = 10;
				_msgPosX = 80;
				addHotSpotUseObjectOn(101, 93, 124, 299, &_r04UseOnFloor, &_inventory[kDustingObjects[i]]);
			}
			for (int i = 0; i < ARRAYSIZE(kDustingObjects); ++i) {
				_msgPosY = 10;
				_msgPosX = 80;
				addHotSpotUseObjectOn(38, 240, 81, 362, &_r04UseOnFloor, &_inventory[kDustingObjects[i]]);
			}
			_flags[kFlagCleanEngravedText] |= _r04UseOnFloor._shownCount;
			if (_flags[kFlagCleanEngravedText]) {
				drawRoomSprite(4);
				if (!_flags[kFlagTakeLadder])
					drawRoomSprite(0);
				showFrame();
				cleaned = true;
			}
		}
	}

	if (cleaned) {
		bool translated = _flags[kFlagTranslateEngravedText] != 0;
		if (!translated) {
			_msgPosY = _msgPosX = 0;
			addHotSpotLook(101, 93, 124, 299, &_r04LookFloor_2);
			_msgPosY = _msgPosX = 0;
			addHotSpotLook(38, 240, 81, 362, &_r04LookFloor_2);
			_msgPosY = _msgPosX = 0;
			addHotSpotUseObjectOn(101, 93, 124, 299, &_r04UseOnFloor_2, &_inventory[0x20]);
			_msgPosY = _msgPosX = 0;
			addHotSpotUseObjectOn(38, 240, 81, 362, &_r04UseOnFloor_2, &_inventory[0x20]);
			_flags[kFlagTranslateEngravedText] |= _r04UseOnFloor_2._shownCount;
			translated = _flags[kFlagTranslateEngravedText] != 0;
		}

		if (translated) {
			_msgPosY = _msgPosX = 0;
			addHotSpotLook(101, 93, 124, 299, &_r04LookFloor_3);
			_msgPosY = _msgPosX = 0;
			addHotSpotLook(38, 240, 81, 362, &_r04LookFloor_3);
		}
	}

	// Crate: examine it, then take the batteries and the screwdriver
	bool emptied = _flags[kFlagEmptyBox] != 0;
	if (!emptied && _flags[kFlagSearchBox]) {
		_msgPosY = _msgPosX = 0;
		addHotSpotTake(18, 35, 27, 327, &_r04TakeTools, &_inventory[0x0A]);
		_flags[kFlagEmptyBox] |= _r04TakeTools._shownCount;
		if (_flags[kFlagEmptyBox]) {
			_inventory[0x34] = 1;
			emptied = true;
		}
	}

	if (!emptied) {
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(125, 55, 25, 275, &_r04LookCrate);
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(65, 80, 0, 335, &_r04LookCrate);
		_flags[kFlagSearchBox] |= _r04LookCrate._shownCount;
	} else {
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(125, 55, 25, 275, &_r04LookCrate_2);
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(65, 80, 0, 335, &_r04LookCrate_2);
	}

	setBackgroundHotspot();
}

/**
 * @brief Cellar entry: one step of the light fade-in per frame, dim with the lever down, full with the lever up
 */
void CastlxEngine::cellarLightStep() {
	_paletteFctStart = 0;
	_paletteFctCounter = 219;
	int maxLevel = _flags[kStatusElectricLever] ? 256 : 30;
	_cellarLightLevel += _flags[kStatusElectricLever] ? 32 : 16;
	int level = _cellarLightLevel;
	if (level <= maxLevel) {
		setScaledPalette(_unkPalette, level);
		return;
	}

	if (_flags[kStatusElectricLever]) {
		_cellarLightLevel = 0x8100;
		level = 256;
	} else {
		// The original goes slightly above 30 here
		_cellarLightLevel |= 0x8000;
	}

	setScaledPalette(_unkPalette, level);
	_paletteFctStart = 219;
	_paletteFctCounter = 37;
	setPaletteFrom(_unkPalette);
	createTransparencyMapping();
}

/**
 * @brief Fade the cellar light to 30 (lever down) or 256 (lever up), 5 by 5
 */
void CastlxEngine::fadeCellarLight(int target) {
	_paletteFctStart = 0;
	_paletteFctCounter = 219;
	int level = _cellarLightLevel & 0x7FFF;
	if (target < level) {
		while (level > target && !shouldQuit()) {
			waitRetrace();
			setScaledPalette(_unkPalette, level);
			level -= 5;
		}
	} else {
		// The original goes up to 263: clamped, as 8-bit colors would overflow
		while (level < target + 8 && !shouldQuit()) {
			waitRetrace();
			setScaledPalette(_unkPalette, MIN(level, 256));
			level += 5;
		}
	}

	setScaledPalette(_unkPalette, target);
	_cellarLightLevel = 0x8000 | target;
	createTransparencyMapping();
	eraseAllMessages();
}

/**
 * @brief The ghost appears and explains its request in three messages
 * @param fromAura - replayed by examining the aura: the ghost sprite was already drawn and the music not restarted first
 */
void CastlxEngine::cellarGhostMission(bool fromAura) {
	if (!fromAura) {
		playMissionSong();
		_flags[kFlagUnkFlag] = 1;
		eraseAllMessages();
		revealSprite(3);
	} else {
		revealSprite(3);
		playMissionSong();
	}

	displayInfoMessage(&_r04InfoGhost, 68, 86);
	waitForClick();
	displayInfoMessage(&_r04InfoGhost_2, 12, 180);
	waitForClick();
	displayInfoMessage(&_r04InfoGhost_3, 190, 200);
	waitForClick();
	drawRoomSprite(6);
	drawRoomSprite(7);
	if (_flags[kFlagCleanEngravedText])
		drawRoomSprite(4);
	showFrame();
	cleanEvents();
}

/**
 * @brief Draw a room sprite on V in 16 steps, more of its pixels at each step, then copy it to F and B
 */
void CastlxEngine::revealSprite(int idx) {
	for (int level = 15; level >= 0; --level) {
		_dissolveLevel = level;
		waitSlowTicks(1);
		waitRetrace();
		if (level)
			_blitDissolveOnce = 1;
		setSpriteCtrlAndBlitOnSurfaceV(idx, 1, 0, 0);
	}

	byte *data;
	int16 y, x, height, width;
	if (getSpriteHeader(1, idx, &data, y, x, height, width)) {
		x &= ~3;
		width = (width + 7) & ~3;
		opCOPYVF(y, x, height, width);
		opCOPYFB(y, x, height, width);
	}
}

/**
 * @brief Stop the current sound and play song 1
 */
void CastlxEngine::playMissionSong() {
	handleExitRoom();
	unkSoundFct(1);
}
void CastlxEngine::hlDiningRoom() { warning("STUB hlDiningRoom"); }
void CastlxEngine::hlLivingRoom() { warning("STUB hlLivingRoom"); }
void CastlxEngine::hlDungeon() { warning("STUB hlDungeon"); }
void CastlxEngine::hlLibrary() { warning("STUB hlLibrary"); }
void CastlxEngine::hlMaevaRoom() { warning("STUB hlMaevaRoom"); }
void CastlxEngine::hlBathroom() { warning("STUB hlBathroom"); }
void CastlxEngine::hlBedroom1() { warning("STUB hlBedroom1"); }
void CastlxEngine::hlBedroom2() { warning("STUB hlBedroom2"); }
void CastlxEngine::hlAttic() { warning("STUB hlAttic"); }

void CastlxEngine::initHardcodedLogic() {
	_hardcodedLogic[0] = &CastlxEngine::hlInit;
	_hardcodedLogic[1] = &CastlxEngine::hlGate;
	_hardcodedLogic[2] = &CastlxEngine::hlHall;
	_hardcodedLogic[3] = &CastlxEngine::hlKitchen;
	_hardcodedLogic[4] = &CastlxEngine::hlCellar;
	_hardcodedLogic[5] = &CastlxEngine::hlDiningRoom;
	_hardcodedLogic[6] = &CastlxEngine::hlLivingRoom;
	_hardcodedLogic[7] = &CastlxEngine::hlDungeon;
	_hardcodedLogic[8] = &CastlxEngine::hlLibrary;
	_hardcodedLogic[9] = &CastlxEngine::hlMaevaRoom;
	_hardcodedLogic[10] = &CastlxEngine::hlBathroom;
	_hardcodedLogic[11] = &CastlxEngine::hlBedroom1;
	_hardcodedLogic[12] = &CastlxEngine::hlBedroom2;
	_hardcodedLogic[13] = &CastlxEngine::hlAttic;
}

void CastlxEngine::loadGst(int fileNumber) {
	Common::String filename = Common::String::format("%02d.GST", fileNumber);
	delete[] _gstPtr;
	_gstPtr = loadFile(filename);
/*
	_guess_postGstSegment = _gstPtr + _decompFileSize;
*/
	_gstEndPtr = _gstPtr + _lastFileSize;

	for (int i = 0; i < 5; ++i)
		_spritePtr[i] = _postGstSegment;
/*
	word1E7D9 = _guess_postGstSegment;
*/
	setDisplayStringQueueIdTo0();
	_nativeCallDepth = 0;

	_label._keyword = "";
	_label._gstLabelPtr = nullptr;

	_curGstPtr = _gstPtr;
}

void CastlxEngine::checkExit() {
	debugC(9, kDebugScan, "checkExit");
	pollInput();

	// Ctrl-C quits. The original also reboots on Ctrl-Alt-Del, not reproduced.
	if (_keyPressed[0x1D] && _keyPressed[0x2E])
		quitGame();
}

/**
 * @brief P pauses the game until another key is pressed. The timer is restored afterwards
 */
void CastlxEngine::handlePauseKey() {
	if (!_keyPressed[0x19])
		return;

	int savedCounter = _int8Counter3;
	cleanEvents();
	while (!shouldQuit()) {
		waitRetrace();
		if (isAnyKeyPressed() && !_keyPressed[0x19])
			break;
	}
	_int8Counter3 = savedCounter;
}

void CastlxEngine::handleGst(byte **buffer) {
	while (_curGstPtr < _gstEndPtr && !shouldQuit()) {
		byte curByte = *_curGstPtr;
		if (!curByte)
			break;

		if (curByte == '#') {
			Common::String comment;
			while (curByte != 0xA && curByte != 0xD && curByte) {
				comment += curByte;
				curByte = *++_curGstPtr;
			}
			debugC(1, kDebugScript, "Handle GST - Comment : %s", comment.c_str());
		}

		if (curByte <= ' ') {
			++_curGstPtr;
			continue;
		}

		checkExit();
		handlePauseKey();

		Common::String nextWord;
		while (curByte > ' ') {
			nextWord += curByte;
			curByte = *++_curGstPtr;
		}

		if (nextWord[0] == ':') {
			_label._keyword = nextWord;
			_label._keyword.deleteChar(0);
			_label._gstLabelPtr = _curGstPtr;
		} else {
			int i;
			for (i = 0; i < 63; ++i) {
				if (nextWord.equalsIgnoreCase(_opcodes[i]._keyword)) {
					(this->*_opcodes[i]._opcodePtr)(&_curGstPtr);
					break;
				}
			}
			if (i == 63)
				warning("Missed word: %s", nextWord.c_str());
		}
	}
	
}

byte *CastlxEngine::loadFile(Common::String &filename) {
	Common::String shortName = filename;
	while (shortName.contains('\\'))
		shortName.deleteChar(0);
	
	Common::File f;
	f.open(Common::Path{shortName});

	if (!f.isOpen()) {
		_lastFileSize = 0;
		return nullptr;
	}

	uint32 sign = f.readUint32BE();
	uint32 tag = MKTAG('C', 'P', 'X', ' ');

	if (sign != tag) {
		_lastFileSize = f.size();
		f.seek(0);
		byte *srcBuffer = new byte[_lastFileSize];
		f.read(srcBuffer, _lastFileSize);
		f.close();
		
		return srcBuffer;
	}

	int targetSize = 0;
	uint8 curByte = f.readByte();
	while (curByte != 0) {
		if (curByte >= 0x30 && curByte <= 0x39)
			targetSize = targetSize * 10 + (curByte - 0x30);
		curByte = f.readByte();
	}

	int bufferSize = ((targetSize / 32768) + 1) * 32768;
	byte *destBuffer = new byte[bufferSize];
	memset(destBuffer, 0, targetSize);
	byte *destPtr = destBuffer;

	for(;;) {
		if (f.pos() >= f.size())
			break;
		int16 val = f.readSint16LE();
		int16 blockSize = 0xFF00 - val;

		byte fct0 = f.readByte();
		byte fct1 = f.readByte();
		byte fct2 = f.readByte();
		byte maskSize = f.readByte();
		byte maskl = 0;
		byte maskh = 0;
		for (int i = 0; i < maskSize; ++i) {
			maskl = (maskl << 1) | 1;
			maskh = (maskh >> 1) | 0x80;
		}

		uint16 bp = 1;
		uint8 carry = 0;
		uint8 oldCarry = 0;
		for (;;) {
			carry = bp & 1;
			bp >>= 1;
			if (!bp) {
				bp = f.readUint16LE();
				oldCarry = carry;
				carry = bp & 1;
				bp >>= 1;
				bp |= (oldCarry << 15);
			}

			if (!carry) {
				switch (fct0) {
				case 0:
					goto compFct0;
				case 1:
					goto compFct1;
				case 2:
					goto compFct2;
				default:
					error("bad fct %d", fct0);
				}
			}

			carry = bp & 1;
			bp >>= 1;
			if (!bp) {
				bp = f.readUint16LE();
				oldCarry = carry;
				carry = bp & 1;
				bp >>= 1;
				bp |= (oldCarry << 15);
			}
			if (!carry) {
				switch (fct1) {
				case 0:
					goto compFct0;
				case 1:
					goto compFct1;
				case 2:
					goto compFct2;
				default:
					error("bad fct %d", fct1);
				}
			}

			switch (fct2) {
			case 0:
				goto compFct0;
			case 1:
				goto compFct1;
			case 2:
				goto compFct2;
			default:
				error("bad fct %d", fct2);
			}

	compFct0:
			*destPtr++ = f.readByte();
			continue;
	compFct1 : {
			int16 cx = 0;
			carry = bp & 1;
			bp >>= 1;
			if (!bp) {
				bp = f.readUint16LE();
				oldCarry = carry;
				carry = bp & 1;
				bp >>= 1;
				bp |= (oldCarry << 15);
				cx = (cx << 1) + carry;
				carry = bp & 1;
				bp >>= 1;
			} else {
				cx = (cx << 1) + carry;
				carry = bp & 1;
				bp >>= 1;
				if (!bp) {
					bp = f.readUint16LE();
					oldCarry = carry;
					carry = bp & 1;
					bp >>= 1;
					bp |= (oldCarry << 15);
				}
			}
			cx = (cx << 1) + carry;
			int16 pos = f.readByte();
			pos |= 0xFF00;
			cx += 2;

			for (; cx > 0; --cx) {
				*destPtr = destPtr[pos];
				++destPtr;
			}
			continue;
			}
	compFct2 : {
			int ax = f.readUint16LE();
			int8 ch = ax & 0xFF;
			ax >>= maskSize;
			ax |= (maskh << 8);
			ch &= maskl;
			int cx = ch;
			if (!cx) {
				cx = f.readByte();
				
				if (!cx) {
					_lastFileSize = targetSize;
					break;
				}
			}
			cx += 2;
			int16 pos = ax;
			for (; cx > 0; --cx) {
				*destPtr = destPtr[pos];
				++destPtr;
			}
			continue;
			}
		}
	}
	// Dump the decompressed file
	Common::DumpFile dump;
	dump.open(Common::Path{shortName + ".dump"});
	dump.write(destBuffer, targetSize);
	dump.flush();
	dump.close();
	return destBuffer;
}

void CastlxEngine::setDisplayStringQueueIdTo0() {
	for (int i = 0; i < 5; ++i)
		_displayStringList[i]._id = 0;
}

Common::Error CastlxEngine::run() {
	// Initialize 640x400 paletted graphics mode
	initGraphics(640, 400);
	_screen = new Graphics::Screen();
	_rnd.setSeed(g_system->getMillis()); // Kick random number generator

	// Set the engine's debugger console
	setDebugger(new Console());

	initOpcodes();
	initHardcodedLogic();
	
	initMouse(0, 0, 629, 399);
	setMousePosition(320, 100);
	_lastTimerMillis = _lastPresentMillis = _lastRetraceMillis = _lastYieldMillis = _system->getMillis();
	initDisplayMode();
	
	/*
	sub1AC99();
	*/

	_byte2C0BF = sub1E033(0, 0, -1,-1);
	
	Common::String filename = "SONG0.OUT";
	_song0 = loadFile(filename);
	filename = "SONG1.OUT";
	_song1 = loadFile(filename);

	// If a savegame was selected from the launcher, start in its room
	int saveSlot = ConfMan.getInt("save_slot");
	int startRoom = 0;
	if (saveSlot != -1 && loadGameState(saveSlot).getCode() == Common::kNoError) {
		startRoom = _pendingRoom;
		_pendingRoom = -1;
	}

	loadGst(startRoom);
	cleanEvents();
	_int8Counter3 = 0;

	// The original quits when the end of the current script is reached
	handleGst(&_word2A302);

	return Common::kNoError;
}

/**
 * @brief Same content as the original CASTLX.BKP: script variables, inventory, trash bin, then the game flags
 */
Common::Error CastlxEngine::syncGame(Common::Serializer &s) {
	if (!s.syncVersion(kSavegameVersion))
		return Common::kUnknownError;

	if (s.isLoading()) {
		resetGameState();
		// The names are defined by 00.GST, which is skipped when a game is loaded from the launcher
		_defineArray[0]._name = "Salle";
		for (int i = 1; i <= 13; ++i)
			_defineArray[i]._name = Common::String::format("Passage%02d", i);
	}

	// _Salle, then _Passage01 to _Passage13 and one more variable
	for (int i = 0; i < 15; ++i) {
		int16 value = _defineArray[i]._value;
		s.syncAsSint16LE(value);
		_defineArray[i]._value = value;
	}

	s.syncBytes(_inventory, sizeof(_inventory));
	s.syncBytes(_trashbin, sizeof(_trashbin));
	s.syncBytes((byte *)_flags, sizeof(_flags));

	if (s.isLoading()) {
		if (s.err())
			return Common::kReadingFailed;
		_pendingRoom = _defineArray[0]._value;
	}

	return Common::kNoError;
}

/**
 * @brief Saving and loading are possible in the rooms, outside of the inventory
 */
bool CastlxEngine::canLoadGameStateCurrently(Common::U32String *msg) {
	return !_savedSpriteBank2;
}

bool CastlxEngine::canSaveGameStateCurrently(Common::U32String *msg) {
	int room = _defineArray[0]._value;
	return room >= 1 && room <= 13 && _pendingRoom == -1 && !_savedSpriteBank2;
}

} // End of namespace Castlx
