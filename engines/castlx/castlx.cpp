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
#include "common/scummsys.h"
#include "common/config-manager.h"
#include "common/debug-channels.h"
#include "common/file.h"
#include "common/system.h"
#include "engines/util.h"
#include "graphics/cursorman.h"
#include "graphics/font.h"
#include "graphics/fontman.h"
#include "graphics/fonts/ttf.h"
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
	_byte1F49D = 0;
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
	_font = nullptr;
	_ownFont = false;

	_word14502 = 0;

	for (int i = 0; i < 62; ++i) {
		_inventory[i] = 0;
		_trashbin[i] = 0;
	}

	// Room 00 flags
	_ageChecked = false;
	// Room 01 flags
	_flagLookTit = _flagUseTit = _flagLookAlley = _flagTakeSeed = 0;
	_flagEnterHall = _flagHearMoanings = _flagHearGhost = _statusLightSwitch = 0;
	_flagTakeAmChair = _flagTakeMessage = _flagTakeMessage_2 = 0;
	_flagSeeKeyInBasin = _flagTakeKeyInBasin = _flagOpenLibraryDoor = _flagOpenBathRoom = 0;
	_flagLookChandelier = _flagLookChandelier_2 = _flagUseRemovableWall = _flagUseLiquorOnUrn = 0;
	_flagUnkFlag = _flagUnkFlag_0 = 0;
	_flagGetMessageFragment = _flagGetParchment = _flagGetMissingRecipePage = _flagUnknownUseObject2 = 0;
	_selectedObjectId = -1;
	memset(_savedPalette, 0, sizeof(_savedPalette));
	_flagLookLadder = 0;
	memset(_inventorySavedPalette, 0, sizeof(_inventorySavedPalette));
	_savedSpriteBank2 = nullptr;
	_int8SlowCounter2 = 0;
	_tickCount = 0;
	
	_hotspot2871.init(35, Common::String("L'utilisation de cet objet ne d\xE9""clenche rien de sp\xE9""cial."), Common::String("RIEN"));
	
	_hotspot2AFE.init(30, Common::String("Il s'agit d'un bronze massif."), Common::String("STATUE"));
	_hotspot2B28.init(30, Common::String("On dirait que les pointes sont moins oxyd\xE9""es que le reste de la statue."), Common::String("POITRINE"));
	_hotspot2B7E.init(0, Common::String(""), Common::String("TETON"));
	_hotspot2B8A.init(30, Common::String("Il fait bien trop noir pour s'aventurer dans l'all\xE9""e. N'oubliez pas que le panneau sur la grille mentionnait 'ATTENTION AUX PIEGES'."), Common::String("PORTE"));
	_hotspot2C1A.init(0, Common::String(""), Common::String("PORTE"));
	_hotspot2C26.init(30, Common::String("A priori, cette demeure semble d\xE9""serte."), Common::String("MAISON"));
	_hotspot2C5A.init(20, Common::String("Une all\xE9""e bien trac\xE9""e et remplie de gravillons."), Common::String("ALLEE"));
	_hotspot2C96.init(30, Common::String("Le gazon ne semble pas avoir \xE9""t\xE9"" tondu r\xE9""cemment."), Common::String("PELOUSE"));
	_hotspot2CD4.init(30, Common::String("Cet arbuste porte des fruits ou des graines. Difficile de d\xE9""terminer son esp\xEA""ce."), Common::String("ARBUSTE"));
	_hotspot2D32.init(35, Common::String("Ok, vous venez de ramasser... $quelques graines."), Common::String("GRAINE"));
	_txtTooManyObjects.init(42, Common::String("Vous ne pouvez pas r\xE9""cup\xE9""rer cet objet, $vous en transportez trop. $D\xE9""posez les objets superflus dans la poubelle de la cuisine."), Common::String("RIEN"));
	_hotspot2D70.init(35, Common::String("Ok, vous venez de ramasser... $une poign\xE9""e de gravillons."), Common::String("GRAVILLONS"));
	_info2E84.init(50, Common::String("Vous finissez par reprendre connaissance..."), Common::String("HALL"));
	_info2EBA.init(50, Common::String("Vous p\xE9n\xE9trez dans un vaste hall $o\xF9 le marbre le dispute aux dorures."), Common::String("ENTREE HALL"));
	_info2F12.init(45, Common::String("Il vous semble entendre $des g\xE9missements venant du sol."), Common::String("CAVE"));
	_info2F56.init(25, Common::String("On dirait bien que quelqu'un appelle. Le son semble provenir du sous-sol."), Common::String("FANTOME"));
	_info2FAE.init(40, Common::String("Les lamentations s'amplifient quand vous vous \xE9loignez du hall.$Cela devient insupportable, $vos tympans vont \xE9""clater.$$Vous sombrez dans l'inconscience."), Common::String(""));
	_hotspot304E.init(35, Common::String("Vous venez d'allumer la lumi\xE8re."), Common::String("INTERRUPTEUR"));
	_hotspot3082.init(35, Common::String("Vous venez d'\xE9teindre la lumi\xE8re."), Common::String("INTERRUPTEUR"));
	_hotspot30B6.init(50, Common::String("Il doit commander l'\xE9""clairage de la pi\xE8""ce"), Common::String("INTERRUPTEUR"));
	_hotspot30F2.init(25, Common::String("Il s'agit d'un v\xE9ritable fauteuil Louis XVI"), Common::String("FAUTEUIL"));
	_hotspot312C.init(25, Common::String("Vous ne pourrez pas l'emmener bien loin et de plus, il a une r\xE9""elle valeur. Fa\xEEtes y donc attention."), Common::String("FAUTEUIL"));
	_hotspot31A0.init(40, Common::String("Voil\xE0 un meilleur emplacement $pour ce fauteuil."), Common::String("ECHAFFAUDAGE"));
	_hotspot3242.init(50, Common::String("L'escalier-double m\xE8ne \xE0 l'\xE9tage sup\xE9rieur $o\xF9 se trouvent bureau et chambres."), Common::String("ESCALIER"));
	_hotspot329E.init(30, Common::String("Indiquez la pi\xE8""ce o\xF9 $vous d\xE9sirez vous rendre."), Common::String("ESCALIER"));
	_hotspot32DC.init(25, Common::String("Cette porte donne acc\xE8s aux cuisines."), Common::String("CUISINE"));
	_hotspot330E.init(0, Common::String(""), Common::String("CUISINE"));
	_hotspot331C.init(0, Common::String(""), Common::String("SORTIE"));
	_hotspot3328.init(0, Common::String(""), Common::String("SALLE A MANGER"));
	_hotspot333C.init(25, Common::String("Il s'agit d'un tableau repr\xE9sentant un jeune \xE9ph\xE8""be dans une posture tr\xE8s onirique."), Common::String("PEINTURE"));
	_hotspot339E.init(45, Common::String("L'esquisse permet d'appr\xE9""cier $le corps parfait d'un jeune mod\xE8le."), Common::String("PEINTURE"));
	_hotspot33EE.init(25, Common::String("En d\xE9pit de l'\xE9""clairage insuffisant, il s'agit de toute \xE9vidence d'un croquis \xE9rotique."), Common::String("PEINTURE"));
	_hotspot3454.init(45, Common::String("Il semble qu'un morceau de papier $soit coinc\xE9 entre le cadre et la toile."), Common::String("MESSAGE"));
	_hotspot34AC.init(25, Common::String("Il est un peu haut pour que vous puissiez l'atteindre."), Common::String("MESSAGE"));
	_hotspot34F0.init(30, Common::String("Vous escaladez pr\xE9""cautionneusement le fauteuil et r\xE9ussissez \xE0 attraper le message."), Common::String("MESSAGE"));
	_hotspot3552.init(25, Common::String("La tenue l\xE9g\xE8re du mod\xE8le d\xE9note avec son port aristocratique."), Common::String("TABLEAU DE MAEVA"));
	_hotspot35A8.init(30, Common::String("La vasque contient une cl\xE9."), Common::String("VASQUE"));
	_hotspot35D0.init(37, Common::String("Vous laissez la vasque mais r\xE9""cup\xE9rez la cl\xE9 qu'elle contenait."), Common::String("VASQUE"));
	_hotspot361C.init(50, Common::String("A moins d'en avoir une utilisation pr\xE9""cise, $pourquoi modifier l'agencement de ce hall?"), Common::String("TABLEAU DE MAEVA"));
	_hotspot368A.init(25, Common::String("Ce tableau est trop bien fix\xE9 au mur."), Common::String("PEINTURE"));
	_hotspot36BE.init(40, Common::String("La porte de la biblioth\xE8que $est ferm\xE9""e \xE0 clef."), Common::String("PORTE BIBLIOTHEQUE"));
	_hotspot3706.init(0, Common::String(""), Common::String("PORTE BIBLIOTHEQUE"));
	_hotspot371E.init(25, Common::String("La serrure est ouverte."), Common::String("PORTE BIBLIOTHEQUE"));
	_hotspot374E.init(25, Common::String("La cl\xE9 ne convient pas \xE0 cette serrure."), Common::String("PORTE"));
	_hotspot3780.init(25, Common::String("La chambre de Ma\xEBva se trouve derri\xE8re."), Common::String("PORTE CHAMBRE DE MAEVA"));
	_hotspot37C4.init(0, Common::String(""), Common::String("PORTE CHAMBRE DE MAEVA"));
	_hotspot37E0.init(40, Common::String("Les chambres d'amis sont \xE0 l'\xE9tage."), Common::String("PORTE CHAMBRE"));
	_hotspot3816.init(0, Common::String(""), Common::String("PORTE CHAMBRE"));
	_hotspot3828.init(0, Common::String(""), Common::String("PORTE CHAMBRE"));
	_hotspot383A.init(35, Common::String("Malheureusement, cette porte semble ferm\xE9""e \xE0 clef."), Common::String("PORTE SALLE DE BAINS"));
	_hotspot3886.init(25, Common::String("La porte est ouverte."), Common::String("PORTE SALLE DE BAINS"));
	_hotspot38B6.init(0, Common::String(""), Common::String("PORTE SALLE DE BAINS"));
	_hotspot38D0.init(35, Common::String("Comme dans les films de James Bond, vous crochetez la serrure.$A votre grande satisfaction, votre tentative est couronn\xE9""e de succ\xE8s."), Common::String("PORTE SALLE DE BAINS"));
	_hotspot3970.init(25, Common::String("Il s'agit d'une pi\xE8""ce de grande valeur qui doit faire son poids."), Common::String("LUSTRE"));
	_hotspot39BE.init(25, Common::String("D\xE9""cidement, ce lustre vous \xE9merveille."), Common::String("LUSTRE"));
	_hotspot39F2.init(35, Common::String("Mais votre satisfaction contemplative se transforme en terreur quand ses fixations c\xE8""dent et qu'il s'\xE9""crase sur vous. $Dans un fracas de verre bris\xE9 vous comprenez que la mal\xE9""diction de Castl'X \xE0 encore frapp\xE9."), Common::String("LUSTRE"));
	_hotspot3AD0.init(25, Common::String("Allons, il est bien mieux o\xF9 il est."), Common::String("LUSTRE"));
	_hotspot3B00.init(30, Common::String("Vous notez qu'un pan de mur peut pivoter."), Common::String("PAROI"));
	_hotspot3B34.init(30, Common::String("Voil\xE0 une cache habilement camoufl\xE9""e. Elle est ind\xE9tectable si on ne connait pas son existence."), Common::String("PAROI"));
	_hotspot3BA0.init(38, Common::String("Elle contient les cendres de Ma\xEBva. $Cela confirme vos pires craintes; $elle a quitt\xE9 notre monde. $Mais peut-\xEAtre qu'en levant $la mal\xE9""diction, pourra-t'elle $revenir parmi les vivants!"), Common::String("URNE"));
	_hotspot3C64.init(45, Common::String("Elle contient une urne fun\xE9raire."), Common::String("CACHE"));
	_hotspot3C90.init(41, Common::String("La potion n\xE9""cessite un ingr\xE9""dient qu'il vous manque. R\xE9""f\xE9rez-vous au livre de recettes ou au message en trois parties."), Common::String("URNE"));
	_hotspot3D10.init(0, Common::String(""), Common::String("URNE"));
	_info3D1C.init(40, Common::String("Vous avez suivi la recette et rajout\xE9 un verre de liqueur du plaisir. $Vous avalez la mixture d'un trait. $Aussit\xF4t, vos sens de la perception $s'en trouvent alt\xE9r\xE9s."), Common::String("URNE"));
	_hotspot3DCC.init(0, Common::String(""), Common::String("URNE"));
	_info3DD6.init(40, Common::String("L'incantation ne peut se faire $qu'en pr\xE9sence de l'urne."), Common::String(" "));
	_infoBBDC.init(40, Common::String("Votre esprit traverse les plans $et contacte celui de la malheureuse."), Common::String(" "));
	_infoBC28.init(40, Common::String("Mais vous voyez l'expression horrifi\xE9""e de Ma\xEBva qui semble fixer un lieu derri\xE8re vous. Vous fa\xEEtes demi-tour et votre sang se glace: votre corps est en train de dispara\xEEtre. Dans votre pr\xE9""cipitation vous n'avez pas du respecter toutes les conditions de l'incantation. Il doit vous manquer un objet familier appartenant \xE0 Ma\xEBva. Il est trop tard, vous voici \xE0 votre tour banni dans les limbes pour l'\xE9ternit\xE9. Vous avez bien rejoint Ma\xEBva mais s\xFBrement pas de la fa\xE7on dont vous l'escomptiez. Castl'X vient de faire une deuxi\xE8me victime."), Common::String(" "));
	_infoBE48.init(31, Common::String("Vous vous dissociez; vous voyez votre corps aller chercher l'urne et vous la rapporter! Est-ce bien-vous? Vous tenez en m\xEAme temps l'objet ayant appartenu \xE0 la d\xE9""funte. Vous \xEAtes \xE0 deux endroits simultan\xE9ment: $\xE0 Castl'X et dans l'Ether. L'effet de la potion se dissipe et bient\xF4t vous retrouverez votre \xE9tat normal. Vous criez pour enjoindre Ma\xEBva de vous accompagner.             Aucune r\xE9ponse. $  Des vertiges vous prennent. $           'MAEVA!'"), Common::String(" "));
	_infoC010.init(40, Common::String("Vous \xE9mergez de l'inconscience.$ Un visage se penche sur vous."), Common::String(" "));
	_infoC056.init(30, Common::String("Bravo, tu as r\xE9ussi \xE0 vaincre la mal\xE9""diction de Castl'X.        Nous voici r\xE9unis ..."), Common::String(" "));
	_infoC0B2.init(30, Common::String("$      (c) MEDIAGOGO 1996      "), Common::String(" "));
	_hotspot2DBA.init(30, Common::String("Les d\xE9pendances ne sont pas accessibles depuis ce c\xF4""t\xE9""-ci de la maison."), Common::String("BARAQUEMENT"));
	
	_infoC068.init(28, Common::String("$  Avant de commencer vous $devez nous pr\xE9""ciser si vous$   avez plus de 18 ans ?$$    (O) Oui     (N) Non$"), Common::String(" "));
	_infoC0DA.init(40, Common::String("$ D\xE9""sol\xE9"" vous n'avez pas l'\xE2""ge requis $        pour jouer \xE0"" CASTL'X$"), Common::String(" "));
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
	if (_ownFont)
		delete _font;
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
		if (header && (uint16)_int8Counter3 <= header->_field1)
			continue;

		if (header)
			header->_field2 = 0;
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


// Index of the ladder in kObjectDescriptions: examining it sets _flagLookLadder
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
	if (_word14502) {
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
	// TODO: in room 4, the original restores colors 0-218 at the current light level of the room
	setPaletteFrom(_unkPalette);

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
			_flagLookLadder = 1;

		_messageMaxLineLength = desc.width;
		showCenteredMessage(desc.text, 0, 200);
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
		pickMessagePosition(message->_field3, y, x);
}

void CastlxEngine::drawMessage(Common::String detail, int16 cx, int16 dx) {
	warning("STUB - drawMessage %s %d %d", detail.c_str(), cx, dx);

	const Graphics::Font *font = getFont();
	
	const char *head = detail.c_str();
	const char *ptr = head;
	int lineCtr = 0;
	int maxLength = 0;
	int maxLineSize = 640 - cx * 2;
	if (_centerMessage && _messageMaxLineLength)
		maxLineSize = _messageMaxLineLength * 10;
	Common::String curLine[10] = {"","","","","","","","","",""};
	Common::String curWord = "";
	while (*ptr) {
		if (*ptr == '$' || !*(ptr + 1)) {
			int lenLine = font->getStringWidth(curLine[lineCtr]);
			int lenWord = font->getStringWidth(curWord);
			if (*ptr == '$')
				++lineCtr;
			if (lenLine + lenWord > maxLineSize)
				++lineCtr;
			else {
				lenLine += lenWord;
				
			}

			if (lenLine > maxLength)
				maxLength = lenLine;
		} else if (*ptr == -1) {
			warning("split found (header?) -1/0xFF");
			break;
		} else if (*ptr == 0x20) {
			curLine[lineCtr] += curWord;
			curWord = *ptr;
			int lenLine = font->getStringWidth(curLine[lineCtr]);
			int lenWord = font->getStringWidth(curWord);
			if (lenLine + lenWord > maxLineSize) {
				if (lenLine > maxLength)
					maxLength = lenLine;

				++lineCtr;
			} else {
				curLine[lineCtr] += curWord;
			}
			curWord = "";
		} else {			
			curWord += *ptr;
			int lenLine = font->getStringWidth(curLine[lineCtr]);
			int lenWord = font->getStringWidth(curWord);
			if (lenLine + lenWord > maxLineSize) {
				if (lenLine > maxLength)
					maxLength = lenLine;

				++lineCtr;
			}
		}
		++ptr;
	}

	int delta = _displayMessageRect ? 10 : 0;
	int posX = cx * 2;
	int posY = dx;
	if (_centerMessage) {
		posX = 320 - (maxLength + delta) / 2;
		posY = dx - lineCtr * font->getFontHeight() / 2;
	}

	int color = 0xFF;
	if (_displayMessageRect) {
		// +2 and -2 are used to cut corner
		_surfaceF->drawLine(posX + 2, posY, posX + maxLength + delta - 1, posY, color);
		_surfaceF->drawLine(posX + 2, posY + lineCtr * font->getFontHeight(), posX + maxLength + delta - 1, posY + lineCtr * font->getFontHeight(), color);
		// vertical line are doubled
		_surfaceF->drawLine(posX, posY + 1, posX, posY + -1 + lineCtr * font->getFontHeight(), color);
		_surfaceF->drawLine(posX + 1, posY + 1, posX + 1, posY - 1 + lineCtr * font->getFontHeight(), color);
		_surfaceF->drawLine(posX + delta + maxLength, posY + 1, posX + delta + maxLength, posY + -1 + lineCtr * font->getFontHeight(), color);
		_surfaceF->drawLine(posX + delta + maxLength + 1, posY + 1, posX + delta + maxLength + 1, posY - 1 + lineCtr * font->getFontHeight(), color);
	}

	// Add Blending effect
	for (int y = posY + 1; y < posY + lineCtr * font->getFontHeight(); ++y) {
		uint8 *destLine = (uint8 *)_surfaceF->getBasePtr(0, y);
		for (int x = posX + 2; x < posX + delta + maxLength; ++x) {
			destLine[x] = _blending1Map[destLine[x]];
		}
	}

	ptr = head;
	int boxX = posX;
	posX += delta / 2;
	for (int i = 0; i < lineCtr; ++i) {
		font->drawString(_surfaceF, curLine[i], posX, posY + i * font->getFontHeight(), font->getStringWidth(curLine[i]), color);
	}

	_messageDuration = detail.size() * 16; // Delay added in order to read message

	// Remember the message area (in 320 coordinates) and save it in B, like the original
	_dirtyY = posY;
	_dirtyX = boxX / 2;
	_dirtyHeight = lineCtr * font->getFontHeight() + 1;
	_dirtyWidth = (delta + maxLength + 2 + 1) / 2 + 1;
	opCOPYFB(_dirtyY, _dirtyX, _dirtyHeight, _dirtyWidth);
}

/**
 * @brief Show a message centered on (160, dx), with lines of at most _messageMaxLineLength characters
 */
void CastlxEngine::showCenteredMessage(Common::String si, int16 cx, int16 dx) {
	_centerMessage = true;
	showMessage(si, cx, dx);
}

void CastlxEngine::showMessage(Common::String si, int16 cx, int16 dx) {
	debugC(5, kDebugScript, "showMessage");
	if (si.empty()) {
		_centerMessage = false;
		return;
	}

	Graphics::Surface *back = _surfaceF;

	switchSurfaceBuffers();
	waitRetrace();
	drawMessage(si, cx, dx);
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

	++message->_field2;
	int16 msgY, msgX;
	getMessagePosition(message, msgY, msgX);

	if (setDisplayStringQueue(message->_field2, msgX, msgY, message->_detail, message)) {
		showMessage(message->_detail, msgX, msgY);
		message->_field1 = _messageDuration + _int8Counter3;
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

	++message->_field2;
	int16 msgY, msgX;
	getMessagePosition(message, msgY, msgX);

	if (setDisplayStringQueue(message->_field2, msgX, msgY, message->_detail, message)) {
		showMessage(message->_detail, msgX, msgY);
		message->_field1 = _messageDuration + _int8Counter3;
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
		// The object must be carried, and be the selected one (_byte1F49D is not tied to an object)
		if (!*slot)
			return;
		if (slot != &_byte1F49D && (slot - _inventory) != (_selectedObjectId & 0xFF))
			return;
	}

	if (!checkHotspot(ax, bx, cx, dx))
		return;

	cleanEvents();
	eraseMouseCursor();
	++message->_field2;
	int16 msgY, msgX;
	getMessagePosition(message, msgY, msgX);

	if (setDisplayStringQueue(message->_field2, msgX, msgY, message->_detail, message)) {
		showMessage(message->_detail, msgX, msgY);
		message->_field1 = _messageDuration + _int8Counter3;
		_flagEnableHotspots = 0;
		_selectedObjectFlags = 0;
	}
}

void CastlxEngine::displayExit(int ax, int bx, int cx, int dx, byte scancode, DisplMessage *message) {
	debugC(9, kDebugScript, "STUB - displayExit");

	if (scancode && _keyPressed[scancode]) {
		eraseAllMessages();
		cleanEvents();
		++message->_field2;
		int16 msgY, msgX;
		getMessagePosition(message, msgY, msgX);

		if (setDisplayStringQueue(message->_field2, msgX, msgY, message->_detail, message)) {
			showMessage(message->_detail, msgX, msgY);
			message->_field1 = _messageDuration + _int8Counter3;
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

	++message->_field2;
	int16 msgY, msgX;
	getMessagePosition(message, msgY, msgX);

	if (setDisplayStringQueue(message->_field2, msgX, msgY, message->_detail, message)) {
		showMessage(message->_detail, msgX, msgY);
		message->_field1 = _messageDuration + _int8Counter3;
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

	++message->_field2;
	int16 msgY, msgX;
	getMessagePosition(message, msgY, msgX);

	if (setDisplayStringQueue(message->_field2, msgX, msgY, message->_detail, message)) {
		showMessage(message->_detail, msgX, msgY);
		message->_field1 = _messageDuration + _int8Counter3;
		_flagEnableHotspots = 0;
	}
}

void CastlxEngine::setBackgroundHotspot() {
	debugC(9, kDebugScript, "setBackgroundHotspot");
	_msgPosY = _msgPosX = 0;
	addHotSpotUseObjectOn(400, 320, 0, 0, &_hotspot2871, nullptr);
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

	int16 posY = spriteCtrl->_param1;
	int16 posX = spriteCtrl->_param2;
	int planeWidth = width / 4;

	for (int plane = 0; plane < 4; ++plane) {
		for (int y = 0; y < height; ++y) {
			int destY = posY + y;
			for (int x = 0; x < planeWidth; ++x) {
				uint8 c = *curPtr++;
				int destX = posX + 4 * x + plane;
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

const Graphics::Font *CastlxEngine::getFont() {
	if (!_font) {
		_font = Graphics::loadTTFFontFromArchive("LiberationMono-Regular.ttf", 10, Graphics::kTTFSizeModeCharacter, 96, Graphics::kTTFRenderModeMonochrome);
		_ownFont = (_font != nullptr);
		if (!_font)
			_font = const_cast<Graphics::Font *>(FontMan.getFontByUsage(Graphics::FontManager::kBigGUIFont));
	}
	return _font;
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
 * @brief Text centered on V. The original uses an 8 pixel wide bitmap font, centered by the caller
 */
void CastlxEngine::drawCenteredTextV(const Common::String &text, int16 y) {
	const Graphics::Font *font = getFont();
	int width = font->getStringWidth(text);
	font->drawString(_surfaceV, text, 320 - width / 2, y, width, 0xFF);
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
	if (_actionMenuMode == 0 && (_word14502 || _messageType != 4)) {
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
		if (!_word14502) {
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

	if (info->_field2)
		return;

	++(info->_field2);
	if (setDisplayStringQueue(info->_field2, cx, dx, info->_detail, info)) {
		showMessage(info->_detail, cx, dx);
		info->_field1 = _messageDuration + _int8Counter3;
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
			header->_field2 = 0;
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

	(this->*_hardcodedLogic[index])();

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

	displayInfoMessage(&_infoC068, 92, 250);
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

	displayInfoMessage(&_infoC0DA, 68, 200);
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
	if (_flagUseTit)
		drawRoomSprite(1);

	if (_flagTakeSeed)
		drawRoomSprite(2);

	showFrame();
	initRoomCommon();
}

/**
 * @brief Common end of the room initializations: fade in, transparency mapping, copy the screen to B and F
 */
void CastlxEngine::initRoomCommon() {
	_paletteFctStart = 0;
	_paletteFctCounter = 256;
	fadeOutPalette2(_unkPalette);

	_blendingCol1[0] = _blendingCol1[1] = _blendingCol1[2] = 110;
	opTRANSPARENCE(nullptr);
	opCOPYVB(0, 0, 400, 320);
	opCOPYVF(0, 0, 400, 320);
	_int8Counter3 = 0;
}

void CastlxEngine::initRoom03() { warning("STUB initRoom03"); }
void CastlxEngine::initRoom04() { warning("STUB initRoom04"); }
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
	
	if (!_flagLookTit) {
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(34, 45, 46, 167, &_hotspot2B28);
		_flagLookTit |= _hotspot2B28._field2;
	}

	if (_flagLookTit && !_flagUseTit) {
		_msgPosY = _msgPosX = 0;
		addHotSpotUse(10, 9, 48, 174, &_hotspot2B7E);
		_flagUseTit |= _hotspot2B7E._field2;

		if (_flagUseTit) {
			drawRoomSpriteAndShow(1);
			unkSoundFct(7);
		}
	}

	if (!_flagUseTit) {
		_msgPosY = 98;
		_msgPosX = 87;
		addHotSpotLook(36, 13, 176, 242, &_hotspot2B8A);
	}

	if (!_flagUseTit) {
		_msgPosY = 98;
		_msgPosX = 87;
		displayExit(36, 13, 176, 242, 0x48, &_hotspot2B8A); // Up arrow
	} else {
		_msgPosY = 98;
		_msgPosX = 87;
		displayExit(36, 13, 176, 242, 0x48, &_hotspot2C1A); // Up arrow
		if (_hotspot2C1A._field2) {
			_hotspot2C1A._field2 = 0;
			goRoom(2);
			return;
		}
	}

	_msgPosY = _msgPosX = 0;
	addHotSpotLook(98, 37, 51, 45, &_hotspot2AFE);
	_msgPosY = _msgPosX = 0;
	addHotSpotLook(262, 75, 27, 138, &_hotspot2AFE);
	_msgPosY = _msgPosX = 0;
	addHotSpotLook(111, 102, 131, 168, &_hotspot2C26);

	if (!_flagLookAlley) {
		_msgPosY = 120;
		_msgPosX = 10;
		addHotSpotTake(51, 50, 139, 365, &_hotspot2D70, &_inventory[0x1C]);
		_msgPosY = 120;
		_msgPosX = 10;
		addHotSpotTake(26, 40, 150, 339, &_hotspot2D70, &_inventory[0x1C]);
		_msgPosY = 120;
		_msgPosX = 10;
		addHotSpotTake(20, 33, 157, 319, &_hotspot2D70, &_inventory[0x1C]);
		_msgPosY = 120;
		_msgPosX = 10;
		addHotSpotTake(16, 24, 165, 303, &_hotspot2D70, &_inventory[0x1C]);
		_msgPosY = 120;
		_msgPosX = 10;
		addHotSpotTake(17, 24, 172, 279, &_hotspot2D70, &_inventory[0x1C]);		
	}

	_msgPosY = 120;
	_msgPosX = 10;
	addHotSpotLook(20, 51, 139, 365, &_hotspot2C5A);
	_msgPosY = 120;
	_msgPosX = 10;
	addHotSpotLook(16, 39, 150, 339, &_hotspot2C5A); // It's also 1 off compared to Take in the original
	_msgPosY = 120;
	_msgPosX = 10;
	addHotSpotLook(20, 33, 157, 319, &_hotspot2C5A);
	_msgPosY = 120;
	_msgPosX = 10;
	addHotSpotLook(16, 24, 165, 303, &_hotspot2C5A); // It's also 1 off compared to Take in the original
	_msgPosY = 120;
	_msgPosX = 10;
	addHotSpotLook(17, 24, 172, 279, &_hotspot2C5A);
	_flagLookAlley |= _hotspot2C5A._field2;

	_msgPosY = 0;
	_msgPosX = 0;
	addHotSpotLook(121, 136, 82, 279, &_hotspot2C96);

	if (!_flagTakeSeed) {
		_msgPosY = 120;
		_msgPosX = 0;
		addHotSpotTake(34, 18, 240, 322, &_hotspot2D32, &_inventory[0]);
		_flagTakeSeed |= _hotspot2D32._field2;
		if (_flagTakeSeed)
			drawRoomSpriteAndShow(2);
	}

	_msgPosY = 0;
	_msgPosX = 0;
	addHotSpotLook(110, 90, 222, 290, &_hotspot2CD4);
	_msgPosY = 0;
	_msgPosX = 0;
	addHotSpotLook(35, 19, 114, 244, &_hotspot2DBA);
	_msgPosY = 0;
	_msgPosX = 0;
	addHotSpotLook(43, 18, 231, 236, &_hotspot2DBA);
	_msgPosY = 0;
	_msgPosX = 0;
	displayExit(35, 19, 114, 244, 0, &_hotspot2DBA);
	_msgPosY = 0;
	_msgPosX = 0;
	displayExit(43, 18, 231, 236, 0, &_hotspot2DBA);
	setBackgroundHotspot();
}

void CastlxEngine::initRoom02() {
	if (_statusLightSwitch) {
		drawRoomSprite(1);
		drawRoomSprite(2);
		drawRoomSprite(3);
		if (_flagTakeMessage_2)
			drawRoomSprite(12);
	}

	if (_flagTakeMessage)
		drawRoomSprite(13);

	if (!_flagTakeAmChair)
		drawRoomSprite(4);

	if (_flagUseRemovableWall)
		drawRoomSprite(0);

	showFrame();
	initRoomCommon();
}

void CastlxEngine::hlHall() {
	// Timed messages
	if (!_flagUnkFlag_0 && _int8Counter3 > 1 && !_flagEnterHall && !isMessageDisplayed()) {
		displayInfoMessage(&_info2EBA, 100, 25);
		++_flagEnterHall;
	}

	if (!_flagUnkFlag_0 && _int8Counter3 > 150 && !_flagHearMoanings) {
		displayInfoMessage(&_info2F12, 20, 320);
		++_flagHearMoanings;
	}

	// Not on the first visit
	if (!_flagUnkFlag_0 && _defineArray[2]._value != 1 && _int8Counter3 > 600 && !_flagHearGhost && !isMessageDisplayed()) {
		displayInfoMessage(&_info2F56, 160, 350);
		++_flagHearGhost;
	}

	// Armchair
	if (!_flagTakeAmChair) {
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(73, 31, 150, 253, &_hotspot30F2);
		_msgPosY = _msgPosX = 0;
		addHotSpotTake(73, 31, 150, 253, &_hotspot312C, &_inventory[1]);
		_flagTakeAmChair |= _hotspot312C._field2;
		if (_flagTakeAmChair)
			drawRoomSpriteAndShow(10);
	} else if (_flagTakeMessage) {
		// The armchair is under the painting
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(73, 28, 78, 253, &_hotspot30F2);
		_msgPosY = _msgPosX = 0;
		addHotSpotTake(73, 28, 78, 253, &_hotspot312C, &_inventory[1]);
		if (_hotspot312C._field2) {
			drawRoomSpriteAndShow(9);
			_flagTakeMessage = 0;
		}
	}

	// Exits
	_msgPosY = _msgPosX = 0;
	displayExit(4, 320, 0, 396, 0x50, &_hotspot331C); // Down arrow
	if (_hotspot331C._field2) {
		_hotspot331C._field2 = 0;
		leaveHall(1);
		return;
	}

	_msgPosY = _msgPosX = 0;
	displayExit(100, 32, 112, 200, 0x48, &_hotspot3328); // Up arrow
	if (_hotspot3328._field2) {
		_hotspot3328._field2 = 0;
		leaveHall(5);
		return;
	}

	_msgPosY = _msgPosX = 0;
	addHotSpotLook(151, 17, 288, 172, &_hotspot32DC);
	_msgPosY = _msgPosX = 0;
	displayExit(151, 17, 288, 172, 0x4D, &_hotspot330E); // Right arrow
	if (_hotspot330E._field2) {
		_hotspot330E._field2 = 0;
		leaveHall(3);
		return;
	}

	// Light switch
	if (!_statusLightSwitch) {
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(17, 6, 104, 256, &_hotspot30B6);
		_msgPosY = _msgPosX = 0;
		addHotSpotUse(17, 6, 104, 256, &_hotspot304E);
		if (_hotspot304E._field2) {
			if (!_statusLightSwitch) {
				unkSoundFct(9);
				_statusLightSwitch = 1;
				drawRoomSprite(1);
				drawRoomSprite(2);
				drawRoomSprite(3);
				if (_flagTakeMessage_2)
					drawRoomSprite(12);
				showFrame();
			}
		} else {
			_msgPosY = _msgPosX = 0;
			addHotSpotLook(60, 26, 77, 189, &_hotspot33EE);
			_msgPosY = _msgPosX = 0;
			addHotSpotLook(58, 23, 153, 192, &_hotspot33EE);
		}
	} else {
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(17, 7, 104, 256, &_hotspot30B6);
		_msgPosY = _msgPosX = 0;
		addHotSpotUse(17, 7, 104, 256, &_hotspot3082);
		if (_hotspot3082._field2 && _statusLightSwitch) {
			unkSoundFct(9);
			_statusLightSwitch = 0;
			drawRoomSprite(6);
			drawRoomSprite(7);
			drawRoomSpriteAndShow(8);
		}
	}

	// Paintings, and the message stuck behind one of them
	if (_statusLightSwitch) {
		bool lookPaintings = true;
		if (!_flagTakeMessage_2) {
			_msgPosY = _msgPosX = 0;
			addHotSpotLook(6, 6, 96, 192, &_hotspot3454);
			if (!_flagTakeMessage) {
				_msgPosY = _msgPosX = 0;
				addHotSpotTake(6, 6, 96, 192, &_hotspot34AC, nullptr);
				_msgPosY = _msgPosX = 0;
				addHotSpotUseObjectOn(60, 26, 77, 189, &_hotspot31A0, &_inventory[1]);
				_msgPosY = _msgPosX = 0;
				addHotSpotUseObjectOn(73, 28, 78, 253, &_hotspot31A0, &_inventory[1]);
				if (_hotspot31A0._field2) {
					_flagTakeMessage = 1;
					_inventory[1] = 0;
					drawRoomSpriteAndShow(13);
					lookPaintings = false;
				}
			} else {
				_msgPosY = _msgPosX = 0;
				addHotSpotTake(6, 6, 96, 192, &_hotspot34F0, &_inventory[0x30]);
				_flagTakeMessage_2 |= _hotspot34F0._field2;
				if (_flagTakeMessage_2)
					drawRoomSpriteAndShow(12);
			}
		}

		if (lookPaintings) {
			_msgPosY = _msgPosX = 0;
			addHotSpotLook(60, 26, 77, 189, &_hotspot339E);
			_msgPosY = _msgPosX = 0;
			addHotSpotLook(58, 23, 153, 192, &_hotspot333C);
		}
	}

	_msgPosY = _msgPosX = 0;
	addHotSpotTake(60, 26, 77, 189, &_hotspot368A, nullptr);
	_msgPosY = _msgPosX = 0;
	addHotSpotTake(58, 23, 153, 192, &_hotspot368A, nullptr);
	_msgPosY = _msgPosX = 0;
	addHotSpotLook(95, 24, 273, 66, &_hotspot3552);

	// Basin and its key
	if (!_flagTakeKeyInBasin) {
		if (!_flagSeeKeyInBasin) {
			_msgPosY = _msgPosX = 0;
			addHotSpotLook(26, 10, 208, 205, &_hotspot35A8);
			_flagSeeKeyInBasin |= _hotspot35A8._field2;
		}

		if (_flagSeeKeyInBasin) {
			_msgPosY = _msgPosX = 0;
			addHotSpotLook(26, 10, 208, 205, &_hotspot35A8);
			_msgPosY = _msgPosX = 0;
			addHotSpotTake(26, 10, 208, 205, &_hotspot35D0, &_inventory[0x28]);
			_flagTakeKeyInBasin |= _hotspot35D0._field2;
		}
	}

	_msgPosY = _msgPosX = 0;
	addHotSpotTake(95, 24, 273, 66, &_hotspot361C, nullptr);

	// Library door
	if (!_flagOpenLibraryDoor) {
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(86, 25, 13, 75, &_hotspot36BE);
		_msgPosY = _msgPosX = 0;
		addHotSpotUseObjectOn(86, 25, 13, 75, &_hotspot371E, &_inventory[0x28]);
		if (_hotspot371E._field2) {
			unkSoundFct(3);
			++_flagOpenLibraryDoor;
			_inventory[0x28] = 0;
		}
	} else {
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(86, 25, 13, 75, &_hotspot371E);
		_msgPosY = _msgPosX = 0;
		displayExit(86, 25, 13, 75, 0x02, &_hotspot3706); // 1
		if (_hotspot3706._field2) {
			_hotspot3706._field2 = 0;
			leaveHall(8);
			return;
		}
	}

	// Upstairs doors
	_msgPosY = _msgPosX = 0;
	addHotSpotUseObjectOn(81, 24, 66, 83, &_hotspot374E, &_inventory[0x28]);
	_msgPosY = _msgPosX = 0;
	addHotSpotUseObjectOn(75, 22, 115, 92, &_hotspot374E, &_inventory[0x28]);
	_msgPosY = _msgPosX = 0;
	addHotSpotUseObjectOn(73, 22, 156, 99, &_hotspot374E, &_inventory[0x28]);
	_msgPosY = _msgPosX = 0;
	addHotSpotUseObjectOn(71, 20, 193, 101, &_hotspot374E, &_inventory[0x28]);
	_msgPosY = _msgPosX = 0;
	addHotSpotLook(81, 24, 66, 83, &_hotspot3780);
	_msgPosY = _msgPosX = 0;
	addHotSpotLook(73, 22, 156, 99, &_hotspot37E0);
	_msgPosY = _msgPosX = 0;
	addHotSpotLook(71, 20, 193, 101, &_hotspot37E0);

	_msgPosY = _msgPosX = 0;
	displayExit(81, 24, 66, 83, 0x03, &_hotspot37C4); // 2
	if (_hotspot37C4._field2) {
		_hotspot37C4._field2 = 0;
		leaveHall(9);
		return;
	}

	_msgPosY = _msgPosX = 0;
	displayExit(73, 22, 156, 99, 0x05, &_hotspot3816); // 4
	if (_hotspot3816._field2) {
		_hotspot3816._field2 = 0;
		leaveHall(11);
		return;
	}

	_msgPosY = _msgPosX = 0;
	displayExit(71, 20, 193, 101, 0x06, &_hotspot3828); // 5
	if (_hotspot3828._field2) {
		_hotspot3828._field2 = 0;
		leaveHall(12);
		return;
	}

	// Bathroom door
	if (!_flagOpenBathRoom) {
		_msgPosY = _msgPosX = 0;
		displayExit(75, 22, 115, 92, 0x04, &_hotspot383A); // 3
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(75, 22, 115, 92, &_hotspot383A);
		_msgPosY = _msgPosX = 0;
		addHotSpotUseObjectOn(75, 22, 115, 92, &_hotspot38D0, &_inventory[0x3B]);
		if (_hotspot38D0._field2) {
			unkSoundFct(12);
			++_flagOpenBathRoom;
		}
	} else {
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(75, 22, 115, 92, &_hotspot3886);
		_msgPosY = _msgPosX = 0;
		displayExit(75, 22, 115, 92, 0x04, &_hotspot38B6); // 3
		if (_hotspot38B6._field2) {
			_hotspot38B6._field2 = 0;
			leaveHall(10);
			return;
		}
	}

	// Chandelier: the third look is fatal
	if (!_flagLookChandelier) {
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(176, 78, 201, 0, &_hotspot3970);
		_flagLookChandelier |= _hotspot3970._field2;
	}

	if (!_flagLookChandelier_2) {
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(176, 78, 201, 0, &_hotspot39BE);
		_flagLookChandelier_2 |= _hotspot39BE._field2;
	}

	_msgPosY = _msgPosX = 0;
	addHotSpotLook(176, 78, 201, 0, &_hotspot39F2);
	if (_hotspot39F2._field2) {
		gameOver();
		return;
	}

	_msgPosY = _msgPosX = 0;
	addHotSpotTake(176, 78, 201, 0, &_hotspot3AD0, nullptr);

	// Stairs
	_msgPosY = _msgPosX = 0;
	addHotSpotLook(86, 42, 0, 242, &_hotspot3242);
	_msgPosY = _msgPosX = 0;
	addHotSpotLook(73, 45, 219, 245, &_hotspot3242);
	_msgPosY = _msgPosX = 0;
	displayExit(86, 42, 0, 242, 0, &_hotspot329E);
	_msgPosY = _msgPosX = 0;
	displayExit(73, 45, 219, 245, 0, &_hotspot329E);

	if (!_flagUnknownUseObject2)
		return;

	// Hidden wall and the urn
	if (!_flagUseRemovableWall) {
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(39, 32, 17, 174, &_hotspot3B00);
		_msgPosY = _msgPosX = 0;
		addHotSpotUse(39, 32, 17, 174, &_hotspot3B34);
		_flagUseRemovableWall |= _hotspot3B34._field2;
		if (!_flagUseRemovableWall)
			return;

		drawRoomSpriteAndShow(0);
	}

	_msgPosY = _msgPosX = 0;
	addHotSpotLook(14, 8, 27, 188, &_hotspot3BA0);
	_msgPosY = _msgPosX = 0;
	addHotSpotLook(22, 19, 22, 182, &_hotspot3C64);

	// At least 2 of the 3 message parts
	if (_flagTakeMessage_2 + _flagGetMessageFragment + _flagGetParchment < 2)
		return;

	// The potion ingredients
	if (!_inventory[0x17] || !_flagGetMissingRecipePage || !_inventory[4] || !_inventory[0x21] || !_inventory[0] || !_inventory[2]) {
		_msgPosY = _msgPosX = 0;
		addHotSpotUseObjectOn(14, 8, 27, 188, &_hotspot3C90, &_inventory[0]);
		_msgPosY = _msgPosX = 0;
		addHotSpotUseObjectOn(14, 8, 27, 188, &_hotspot3C90, &_inventory[4]);
		_msgPosY = _msgPosX = 0;
		addHotSpotUseObjectOn(14, 8, 27, 188, &_hotspot3C90, &_inventory[0x17]);
		// The original passes a wrong pointer instead of _inventory[2] here, so this hotspot never triggers
		_msgPosY = _msgPosX = 0;
		addHotSpotUseObjectOn(14, 8, 27, 188, &_hotspot3C90, &_inventory[0x21]);
		return;
	}

	if (!_flagUseLiquorOnUrn) {
		_msgPosY = _msgPosX = 0;
		addHotSpotUseObjectOn(14, 8, 27, 188, &_hotspot3D10, &_inventory[0]);
		_msgPosY = _msgPosX = 0;
		addHotSpotUseObjectOn(14, 8, 27, 188, &_hotspot3D10, &_inventory[4]);
		_msgPosY = _msgPosX = 0;
		addHotSpotUseObjectOn(14, 8, 27, 188, &_hotspot3D10, &_inventory[0x17]);
		_msgPosY = _msgPosX = 0;
		addHotSpotUseObjectOn(14, 8, 27, 188, &_hotspot3D10, &_inventory[2]);
		_msgPosY = _msgPosX = 0;
		addHotSpotUseObjectOn(14, 8, 27, 188, &_hotspot3D10, &_inventory[0x21]);
		_flagUseLiquorOnUrn |= _hotspot3D10._field2;
		if (!_flagUseLiquorOnUrn)
			return;

		if (!drinkPotion())
			return;
	}

	// The incantation, with an object that belonged to Maeva
	static const int familiarObjects[] = { 0x0E, 0x12, 0x33, 0x3D, 0x29 };
	for (int i = 0; i < ARRAYSIZE(familiarObjects); ++i) {
		_msgPosY = _msgPosX = 0;
		addHotSpotUseObjectOn(14, 8, 27, 188, &_hotspot3DCC, &_inventory[familiarObjects[i]]);
	}

	if (_hotspot3DCC._field2)
		endGame();
}

/**
 * @brief The potion is drunk at the urn: the spirit travels to Maeva
 * @return false if no object of Maeva is carried: the game is over
 */
bool CastlxEngine::drinkPotion() {
	eraseAllMessages();
	displayInfoMessage(&_info3D1C, 60, 130);
	waitSlowTicks(100);
	waitRetrace();
	eraseAllMessages();

	memcpy(_savedPalette, _unkPalette2, 768);
	setNegativeGrayPalette();
	memcpy(_unkPalette, _unkPalette2, 768);
	_blendingCol1[0] = _blendingCol1[1] = _blendingCol1[2] = 200;
	createTransparencyMapping();
	displayInfoMessage(&_info3D1C, 60, 130);
	waitForClick();

	displayInfoMessage(&_infoBBDC, 86, 200);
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
	displayInfoMessage(&_infoBBDC, 86, 200);

	if (_inventory[0x0E] || _inventory[0x33] || _inventory[0x12] || _inventory[0x3D] || _inventory[0x29])
		return true;

	waitForClick();
	memcpy(_unkPalette2, _savedPalette, 768);
	_blendingCol1[0] = _blendingCol1[1] = _blendingCol1[2] = 110;
	createTransparencyMapping();
	displayInfoMessage(&_infoBC28, 70, 70);
	gameOver();
	return false;
}

/**
 * @brief The incantation succeeds: final messages, then back to the start
 */
void CastlxEngine::endGame() {
	eraseAllMessages();
	displayInfoMessage(&_infoBE48, 50, 70);
	waitForClick();
	displayInfoMessage(&_infoC010, 76, 240);
	waitForClick();
	// TODO: the original switches to another palette here, not identified yet
	waitRetrace();
	drawRoomSpriteAndShow(11);
	_blendingCol1[0] = _blendingCol1[1] = _blendingCol1[2] = 110;
	createTransparencyMapping();
	displayInfoMessage(&_infoC056, 86, 352);
	handleExitRoom();
	unkSoundFct(1);
	waitForClick();
	displayInfoMessage(&_infoC0B2, 86, 356);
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
	if (_flagUseLiquorOnUrn) {
		eraseAllMessages();
		displayInfoMessage(&_info3DD6, 90, 200);
		return;
	}

	if (_flagUnkFlag) {
		goRoom(room);
		return;
	}

	eraseAllMessages();
	if (room == 1 || room == 3 || _flagUnkFlag_0) {
		goRoom(room);
		return;
	}

	int16 msgY, msgX;
	pickMessagePosition(_info2FAE._field3, msgY, msgX);
	displayInfoMessage(&_info2FAE, msgX, msgY);
	_info2FAE._field2 = 0;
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
	displayInfoMessage(&_info2E84, 56, 180);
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
 * @todo Add the flags of the other rooms when they are implemented
 */
void CastlxEngine::resetGameState() {
	_flagLookTit = _flagUseTit = _flagLookAlley = _flagTakeSeed = 0;
	_flagLookLadder = 0;
	_flagEnterHall = _flagHearMoanings = _flagHearGhost = _statusLightSwitch = 0;
	_flagTakeAmChair = _flagTakeMessage = _flagTakeMessage_2 = 0;
	_flagSeeKeyInBasin = _flagTakeKeyInBasin = _flagOpenLibraryDoor = _flagOpenBathRoom = 0;
	_flagLookChandelier = _flagLookChandelier_2 = _flagUseRemovableWall = _flagUseLiquorOnUrn = 0;
	_flagUnkFlag = _flagUnkFlag_0 = 0;
	_flagGetMessageFragment = _flagGetParchment = _flagGetMissingRecipePage = _flagUnknownUseObject2 = 0;

	memset(_inventory, 0, sizeof(_inventory));
	memset(_trashbin, 0, sizeof(_trashbin));
	++_inventory[0x26];
	for (int i = 0; i < 16; ++i)
		_defineArray[i]._value = 0;
}

void CastlxEngine::hlKitchen() { warning("STUB hlKitchen"); }
void CastlxEngine::hlCellar() { warning("STUB hlCellar"); }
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

	// If a savegame was selected from the launcher, load it
	int saveSlot = ConfMan.getInt("save_slot");
	if (saveSlot != -1)
		(void)loadGameState(saveSlot);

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

	loadGst(0);
	cleanEvents();
	_int8Counter3 = 0;

	// The original quits when the end of the current script is reached
	handleGst(&_word2A302);

	return Common::kNoError;
}

Common::Error CastlxEngine::syncGame(Common::Serializer &s) {
	// The Serializer has methods isLoading() and isSaving()
	// if you need to specific steps; for example setting
	// an array size after reading it's length, whereas
	// for saving it would write the existing array's length
	int dummy = 0;
	s.syncAsUint32LE(dummy);

	return Common::kNoError;
}

} // End of namespace Castlx
