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
	_system->getPaletteManager()->setPalette(palette, _paletteFctStart, _paletteFctCounter);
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

void CastlxEngine::handleInventory() {
	warning("STUB - handleInventory");
	if (_word14502) {
		eraseAllMessages();
	} else {
		warning("STUB - inventory?");
	}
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

	int posX = cx * 2;
	int posY = dx;
	int delta = 0;
	int color = 0xFF;
	if (_displayMessageRect) {
		delta = 10;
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
	posX += delta / 2;
	for (int i = 0; i < lineCtr; ++i) {
		font->drawString(_surfaceF, curLine[i], posX, posY + i * font->getFontHeight(), font->getStringWidth(curLine[i]), color);
	}

	_messageDuration = detail.size() * 16; // Delay added in order to read message

	// Remember the message area (in 320 coordinates) and save it in B, like the original
	_dirtyY = dx;
	_dirtyX = cx;
	_dirtyHeight = lineCtr * font->getFontHeight() + 1;
	_dirtyWidth = (delta + maxLength + 2 + 1) / 2 + 1;
	opCOPYFB(_dirtyY, _dirtyX, _dirtyHeight, _dirtyWidth);
}

void CastlxEngine::showMessage(Common::String si, int16 cx, int16 dx) {
	debugC(5, kDebugScript, "showMessage");
	_centerMessage = false;
	if (si.empty())
		return;

	Graphics::Surface *back = _surfaceF;

	switchSurfaceBuffers();
	waitRetrace();
	drawMessage(si, cx, dx);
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

void CastlxEngine::addHotSpotUseObjectOn(int16 ax, int16 bx, int16 cx, int16 dx, DisplMessage *message, DisplMessage *bp) {
	debugC(9, kDebugScript, "addHotspotUseObjectOn");
	// Only when an inventory object is selected
	if (!_flagEnableHotspots || !(_selectedObjectFlags & 0x80))
		return;

	if (bp != nullptr) {
		if (bp->_field1 == 0)
			return;

		warning("TODO - addHotSpotUseObjectOn - check if inventory");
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
		_flagEnableHotspots = false;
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
	_int8Counter3 += (int)(_timerAccum / tickUnit);
	_timerAccum %= tickUnit;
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
			// TODO: the original blacks out the palette here. Skipped while the inventory is a stub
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
	if (setDisplayStringQueue(info->_field2, cx, dx, info->_detail, info)) 
		showMessage(info->_detail, cx, dx);	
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
	
	_paletteFctStart = 0;
	_paletteFctCounter = 256;
	fadeOutPalette2(_unkPalette);

	_blendingCol1[0] = _blendingCol1[1] = _blendingCol1[2] = 110;
	opTRANSPARENCE(nullptr);
	opCOPYVB(0, 0, 400, 320);
	opCOPYVF(0, 0, 400, 320);
	_int8Counter3 = 0;
}

void CastlxEngine::initRoom02() { warning("STUB initRoom02"); }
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

void CastlxEngine::hlHall() { warning("STUB hlHall"); }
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
