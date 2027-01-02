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

#include "common/array.h"
#include "common/config-manager.h"
#include "common/file.h"
#include "common/ptr.h"
#include "common/savefile.h"
#include "common/system.h"
#include "common/textconsole.h"
#include "engines/metaengine.h"

#include "xentar/format.h"
#include "xentar/map.h"
#include "xentar/xentar.h"

namespace Xentar {

/** Text of the first command of the File menu */
static const uint16 kFileMenuText = 0x154B;

/** Palette of the start, in the format of the pictures */
static const byte kInitialPalette[] = {
	0x00, 0x00, 0x6D, 0x07, 0xC4, 0x00, 0x63, 0x0D, 0xE3, 0x09, 0xFB, 0x0C, 0xF6, 0x0F, 0xFF, 0x0F,
	0x00, 0x00, 0x75, 0x06, 0xB7, 0x09, 0xBB, 0x09, 0x37, 0x07, 0x6A, 0x0A, 0x56, 0x05, 0x79, 0x07
};

/** Path of a DOS file name. The drive is ignored, as all the files are in the game directory. */
static Common::Path getPath(const Common::String &name) {
	Common::String path(name);
	if (path.size() >= 2 && path[1] == ':')
		path.erase(0, 2);
	if (path.hasPrefix("\\"))
		path.deleteChar(0);

	return Common::Path(path, '\\');
}

bool XentarEngine::fileExists(const Common::String &name) const {
	if (isSaveName(name))
		return _system->getSavefileManager()->exists(getSaveFileName(name));

	const Common::Path path = getPath(name);
	return !path.empty() && Common::File::exists(path);
}

/**
 * Tell if a name is the one of a DOS device. It is also converted to upper case.
 *
 * ICP host function 0xFF
 *
 * @return 0, or a number that depends on the device
 */
uint XentarEngine::isDosDeviceName(uint16 name) {
	static const char *const kDevices[] = { "AUX", "NUL", "PRN", "CON" };

	for (uint16 cur = name; _icpScript.getByte(cur); ++cur) {
		const byte c = _icpScript.getByte(cur);
		if ((c >= 0x81 && c < 0xA0) || (c >= 0xE0 && c < 0xF0))
			++cur;	// Japanese character, with two bytes
		else if (c >= 'a' && c <= 'z')
			_icpScript.setByte(cur, c - 'a' + 'A');
	}

	const Common::String text = _icpScript.getString(name);
	for (uint i = 0; i < ARRAYSIZE(kDevices); ++i) {
		if (text == kDevices[i])
			return i + 1;
	}
	return 0;
}

/**
 * Copy the name of a file, with another extension.
 *
 * ICP host function 0x62
 *
 * @param extension	without the dot
 */
void XentarEngine::pathSetExtension(uint16 dst, uint16 src, uint16 extension) {
	const bool isDevice = isDosDeviceName(src) != 0;

	Common::String path = _icpScript.getString(src);
	if (!isDevice) {
		const size_t dot = path.findLastOf('.');
		if (dot == Common::String::npos || path.c_str()[dot + 1] == '\\')
			path += '.';
		else
			path = path.substr(0, dot + 1);
	}
	path += _icpScript.getString(extension);

	for (uint i = 0; i <= path.size(); ++i)
		_icpScript.setByte(dst + i, path.c_str()[i]);
}

/**
 * Load a part of a file into the memory of the scripts, or into a block given by farAlloc().
 * The saved games are in the ScummVM saves directory.
 *
 * @return the number of bytes read, 0 when the file is missing
 */
uint32 XentarEngine::loadFile(const Common::String &name, uint16 segment, uint16 offset, uint16 position, uint32 size) {
	Common::ScopedPtr<Common::SeekableReadStream> file;
	if (isSaveName(name)) {
		file.reset(_system->getSavefileManager()->openForLoading(getSaveFileName(name)));
		ExtendedSavegameHeader header;
		_saveDescription.clear();
		if (file && MetaEngine::readSavegameHeader(file.get(), &header)) {
			setTotalPlayTime(header.playtime);
			_saveDescription = header.description;
		}
	} else {
		file.reset(SearchMan.createReadStreamForMember(getPath(name)));
	}
	if (!file || !file->seek(position))
		return 0;

	return loadData(*file, segment, offset, size);
}

/** Load data into the memory of the scripts, or into a block given by farAlloc(). */
uint32 XentarEngine::loadData(Common::SeekableReadStream &stream, uint16 segment, uint16 offset, uint32 size) {
	if (Common::Array<byte> *block = getFarBlock(segment)) {
		if (offset > block->size() || size > block->size() - offset)
			error("XentarEngine::loadData: Can't load %u bytes in the block", size);
		return stream.read(block->data() + offset, size);
	}
	return _icpScript.loadData(stream, segment, offset, size);
}

/**
 * Load an entry of a volume.
 *
 * The original can also allocate a far block, or only give the size of the entry,
 * but the scripts never do it.
 *
 * @param segment	block given by farAlloc(), or 0 for the memory of the scripts
 * @param offset	0xFFFF to allocate the memory with nearAlloc()
 * @return the offset of the data, or 0 when the entry is empty
 */
uint16 XentarEngine::volLoad(uint16 segment, uint16 offset, uint volume, uint entry) {
	uint32 size;
	const bool useRatedArt = _icpScript.getCommonByte(kCommonUseRatedArt) != 0;
	const bool quiet = _icpScript.getCommonByte(kCommonVolQuiet) != 0;
	Common::ScopedPtr<Common::SeekableReadStream> stream(_volumes.openEntry(volume, entry, useRatedArt, size, quiet));
	if (!stream)
		return 0;

	if (offset == 0xFFFE || (!segment && !offset))
		error("XentarEngine::volLoad: Unexpected address %04X:%04X", segment, offset);

	if (offset == 0xFFFF) {
		segment = 0;
		offset = _icpScript.nearAlloc(size);
	}

	loadData(*stream, segment ? segment : (uint16)IcpScript::kDataSegment, offset, size);
	return offset;
}

/**
 * Open an entry of a volume.
 *
 * The scripts only do it to know if the uncensored volume is there, then close it,
 * so the volume isn't kept open.
 *
 * @return a DOS file handle, or 0
 */
uint16 XentarEngine::volOpenEntry(uint volume, uint entry) {
	const uint16 kHandle = 5;	// the first one that DOS gives

	uint32 size;
	const bool useRatedArt = _icpScript.getCommonByte(kCommonUseRatedArt) != 0;
	const bool quiet = _icpScript.getCommonByte(kCommonVolQuiet) != 0;
	Common::ScopedPtr<Common::SeekableReadStream> stream(_volumes.openEntry(volume, entry, useRatedArt, size, quiet));

	return stream ? kHandle : 0;
}

/** Random generator of the original. The scripts need the same values. */
static uint16 randNext(uint16 seed) {
	const byte low = seed & 0xFF;
	const byte high = seed >> 8;
	const byte mixed = low * 4 + high;

	const uint16 value = ((mixed << 8) | low) * 4 + low;
	// The two bytes are added without a carry
	return (byte)(value + 0x19) | ((byte)((value >> 8) + high + 0x36) << 8);
}

/** Give the 38 values that follow a seed. KX.CRD has one for each scene of the gallery that was unlocked. */
void XentarEngine::randomFillSeeded(uint16 values, uint16 seed) {
	for (uint i = 0; i < 38; ++i) {
		seed = randNext(seed);
		_icpScript.setWord(values + i * 2, seed);
	}
}

// ICP host function 0xA1
// Prepare a number for the messages with @SS.
void XentarEngine::formatNumber(uint16 number) {
	// TODO: The other languages have another format
	_icpScript.setString(IcpScript::getCommonPointer(kCommonFormattedText), Common::String::format("%u", number));
}

/**
 * Functions of the engine that the scripts can call.
 *
 * The arguments always have 16 bits, and the strings are near pointers.
 *
 * @return false if the function isn't implemented yet
 */
bool XentarEngine::callHostFunction(uint16 function, const Common::Array<uint16> &args, uint16 &result) {
	result = 0;

	switch (function) {
	case 0x00:
		_anims.setup(args[0], args[1]);
		break;
	case 0x01:
		_anims.start(args[0]);
		break;
	case 0x02:
		_anims.playWait(args[0]);
		break;
	case 0x03:
		_anims.stop(args[0]);
		break;
	case 0x04:
		_anims.playAllWait();
		break;
	case 0x05:
		_anims.stopAll();
		break;
	case 0x06:
		_anims.playBlocking(args[0]);
		break;
	case 0x07:
		_anims.update();
		break;
	case 0x08:
		_anims.free();
		break;
	case 0x09:
		animLoad(kVolPicA, kVolAsq, _animSet);
		break;
	case 0x0B:
		mapInitObjects();
		break;
	case 0x0C:
		result = mapUpdateObjects();
		break;
	case 0x0D:
		mapShowObject(args[0]);
		break;
	case 0x0E:
		mapHideObject(args[0]);
		break;
	case 0x0F:
		mapPlaceParty(args[0]);
		break;
	case 0x10:
		mapRedraw();
		break;
	case 0x11:
		mapSetObjectMode(args[0], args[1]);
		break;
	case 0x12:
		result = mapFindZone();
		break;
	case 0x13:
		mapPlaceParty(args[0], true);
		break;
	case 0x14:
		mapCopyTiles(Common::Rect(args[0], args[1], args[2] + 1, args[3] + 1), args[4], args[5]);
		break;
	case 0x15:
	case 0xEB:
		soundStop();
		break;
	case 0x16:
		result = soundIsPlaying();
		break;
	case 0x17:
		soundWait();
		break;
	case 0x18:
		result = soundPlayVoice(args[0]);
		break;
	case 0x19:
		timerSet(args[0], args[1]);
		break;
	case 0x1B:
		delay(args[0]);
		break;
	case 0x1C:
		result = timerIsElapsed(args[0]);
		break;
	case 0x1D:
		musicPlay((int16)args[0]);
		break;
	case 0x1E:
		musicStop();
		break;
	case 0x1F:
		musicPlayFade((int16)args[0], args[1]);
		break;
	case 0x20:
		musicFadeOut(args[0]);
		break;
	case 0x21:
		musicWaitFade();
		break;
	case 0x22:
		result = musicLoad((int16)args[0]);
		break;
	case 0x27:
		musicFadeOutSlow();
		break;
	case 0xE7:
		musicApplyVolume();
		break;
	case 0x10A:
		musicChange((int16)args[0]);
		break;
	case 0x23:
		musicPlayArea((int16)args[0]);
		break;
	case 0x24:
		musicPush((int16)args[0]);
		break;
	case 0x25:
		musicPop();
		break;
	case 0x26:
		musicPushEx((int16)args[0], args[1] != 0);
		break;
	case 0x28:
		musicPlayBattle();
		break;
	case 0x100:
		musicPlayJingle((int16)args[0], args[1] != 0);
		break;
	case 0x29:
		_textCursor = Common::Point(args[0], args[1]);
		break;
	case 0x2A:
		txtSetFgBg(args[0], args[1]);
		break;
	case 0x2D:
		txtFormFeed();
		break;
	case 0x34:
		_textCursor.x = args[0];
		break;
	case 0x36:
		txtSetWindow((int16)args[0], (int16)args[1], (int16)args[2], (int16)args[3]);
		break;
	case 0x37:
		_textStyle |= args[0];
		break;
	case 0x38:
		_textStyle &= ~args[0];
		break;
	case 0x3A:
		txtPutsAligned(_icpScript.getString(args[0]), (int16)args[1], args[2]);
		break;
	case 0x3B:
		txtSetFgBg(args[0], args[1]);
		_textShadowColor = args[2];
		break;
	case 0x3C:
		txtClearSpan((int16)args[0], args[1] != 0);
		break;
	case 0x3E:
		txtPushCursor();
		break;
	case 0x3F:
		txtPopCursor();
		break;
	case 0x42:
		boxFillRect(args[0], args[1], args[2], args[3], args[4]);
		break;
	case 0x44:
		boxDrawFrameShadow(args[0], args[1], args[2], args[3], args[4]);
		break;
	case 0x45:
		_boxColor = args[0];
		break;
	case 0x46:
		boxDrawFrame(args[0], args[1], args[2], args[3], args[4]);
		break;
	case 0x47:
		result = takeClicks(_leftClicks);
		break;
	case 0x48:
		result = takeClicks(_rightClicks);
		break;
	case 0x4A:
		cursorHide();
		break;
	case 0x4B:
		cursorRestore();
		break;
	case 0x4C:
		mouseHide();
		break;
	case 0x4D:
		mouseShow();
		break;
	case 0x4E:
		rectCenter(args[0], args[1]);
		break;
	case 0x4F:
		sequenceLoad(args[0]);
		break;
	case 0x50:
		picShow((int16)args[0]);
		break;
	case 0x51:
		picDraw(args[0]);
		break;
	case 0x52:
		picDraw(args[0], kPaletteStore);
		break;
	case 0x55:
		mapLoad(args[0]);
		break;
	case 0x57:
		uiSetFrame(args[0]);
		break;
	case 0x58:
		result = textLoadForScript(args[0]);
		break;
	case 0x5B:
		result = saveListFiles();
		break;
	case 0x5C:
	case 0x61:
		result = fileExists(_icpScript.getString(args[0]));
		break;
	case 0x5D:
		saveWriteHeader(args[0]);
		break;
	case 0x5E:
		result = saveCheckHeader(args[0]);
		break;
	case 0x5F:
		picShowPending();
		break;
	case 0x60:
		result = saveDelete(_icpScript.getString(args[0]));
		break;
	case 0x62:
		pathSetExtension(args[0], args[1], args[2]);
		break;
	case 0x63:
		result = loadFile(_icpScript.getString(args[0]), args[1], args[2], args[3], (args[4] << 16) | args[5]);
		break;
	case 0x64:
		result = volLoad(args[0], args[1], args[2], args[3]);
		break;
	case 0x65:
		inputFlush();
		break;
	case 0x66:
		result = inputPollKey();
		break;
	case 0x68:
		gameIdle();
		break;
	case 0x7D:
		mapScrollView();
		break;
	case 0x8B:
		picShowOver(args[0]);
		break;
	case 0x8C:
		_isInMainLoop = true;
		result = mainLoop();
		_isInMainLoop = false;
		break;
	case 0x8A:
		result = menuItemList(args[0], args[1], args[2], args[3], args[4], args[5]);
		break;
	case 0x8D:
		memberChooseGauge(args[0]);
		break;
	case 0x8E:
		memberChooseTactic(args[0]);
		break;
	case 0x8F:
		memberChooseTarget(args[0]);
		break;
	case 0x69:
	case 0x97:
		menuDrawHighlight();
		break;
	case 0x6A:
		// Only the list of the saved games has these flags
		if (args[1] == (kMenuCancel | kMenuOtherArrows) && _icpScript.getCommonWord(kCommonSaveList) &&
				(_startSlot >= 0 || !ConfMan.getBool("originalsaveload"))) {
			result = saveChooseEntry();
		} else if (_startSlot >= 0 && args[1] == kMenuVertical) {
			// Restore, in the menu of the title
			_icpScript.setCommonVariable(kCommonMenuSelection, 1);
			result = kKeyReturn;
		} else {
			result = menuRun(args[0], args[1], args[2], args[3], (int16)args[4]);
		}
		break;
	case 0x6B:
		result = inputWaitTimeout(args[0]);
		break;
	case 0x6C:
		result = inputPollChar();
		break;
	case 0x6D:
		inputWaitRelease();
		break;
	case 0x6E:
		inputWaitAny();
		break;
	case 0x6F:
		result = inputGet();
		break;
	case 0x70:
		setPalette16(kInitialPalette);
		break;
	case 0x71:
		palSetCurrent();
		break;
	case 0x72:
		palFadeIn();
		break;
	case 0x73:
		palFadeOut();
		break;
	case 0x74:
		screenClear();
		break;
	case 0x75:
		backbufClear();
		break;
	case 0x79:
		// Between the two pages of the VRAM, given by their offsets: destination, source
		copyArea(args[0] ? kPageHidden : kPageVram, Common::Point(), args[1] ? kPageHidden : kPageVram, Common::Rect(_screen->w, _screen->h));
		break;
	case 0x7A:
		result = backbufSaveView();
		break;
	case 0x7B:
		backbufRestoreView(args[0]);
		break;
	case 0x7E:
		screenUpdate();
		break;
	case 0x7F:
		screenUpdateMoves();
		break;
	case 0x80:
		statusDrawPanel();
		break;
	case 0x81:
		statusDrawAttackGauge(args[0]);
		break;
	case 0x82:
		statusDrawTarget(args[0]);
		break;
	case 0x83:
		statusDrawTactic(args[0]);
		break;
	case 0x84:
		statusDrawHp(args[0]);
		break;
	case 0x85:
		statusDrawMp(args[0]);
		break;
	case 0x86:
		statusDrawGold();
		break;
	case 0x87:
		mapUpdateViewEnd();
		break;
	case 0x88:
		result = msgGetSystem(args[0]);
		break;
	case 0x89:
		result = msgGetScene(args[0]);
		break;
	case 0x90:
		sceneSetBackground(args[0]);
		break;
	case 0x91:
	{
		bool isCancelled;
		do {
			isCancelled = false;
			result = menuChoose(args[0], args[1], args[2], args[3], (int16)args[4]);
			// The File menu. Its first line is the name of the current saved game, when there is one
			if (args[1] == kFileMenuText && !ConfMan.getBool("originalsaveload"))
				result = saveChooseCommand((int16)result, args[1] - args[0], isCancelled);
		} while (isCancelled && !shouldQuit());
		break;
	}
	case 0x92:
		menuBuildFromTexts(args[2], args[3], args[4], (int16)args[7]);
		msgwinLayout((int16)args[0], (int16)args[1], IcpScript::getCommonPointer(kCommonMenuText), args[5],
			IcpScript::getCommonPointer(kCommonWindowRects), args[6]);
		result = menuRunOpen(kMenuVertical | kMenuCancel, args[5]);
		break;
	case 0x93:
		result = msgInputString((int16)args[0], (int16)args[1], args[2], args[3], args[4]);
		break;
	case 0x94:
		msgShowWait(args[0]);
		break;
	case 0x95:
		result = msgAsk(args[0], args[1]);
		break;
	case 0x96:
		menuSetSelection((int16)args[0]);
		break;
	case 0x98:
		screenDissolveView();
		break;
	case 0x99:
		result = menuChooseColumn(args[0], args[1]);
		break;
	case 0x9A:
		msgwinPrint(args[0]);
		break;
	case 0x9B:
		result = menuRunOpen(args[0], args[1]);
		break;
	case 0x9C:
		mapDissolveView();
		break;
	case 0xA0:
		fightDamage(args[0], args[1]);
		break;
	case 0xA1:
		formatNumber(args[0]);
		break;
	case 0x9D:
		fightDrawScreen();
		break;
	case 0x9E:
		result = fightRun();
		break;
	case 0x9F:
		fightDrawEnemyBars(args[0]);
		break;
	case 0xA2:
		itemUseOne(args[0]);
		break;
	case 0xA3:
		result = _icpScript.nearAlloc(args[0]);
		break;
	case 0xA4:
		result = farAlloc((args[0] << 16) | args[1]);
		break;
	case 0xA5:
		_icpScript.nearFree(args[0]);
		break;
	case 0xA6:
		farFree(args[0]);
		break;
	case 0xAA:
		pagePush(args[0]);
		break;
	case 0xAB:
		pagePop();
		break;
	case 0xAD:
		pageSelect(kPageVram);
		break;
	case 0xAE:
		pageSelect(kPageBack);
		break;
	case 0xA9:
		map3dToggle();
		break;
	case 0xAF:
		pageSelect(kPageBack2);
		break;
	case 0xB0:
		pageSelect(kPageVram);
		break;
	case 0xB1:
		pageSelect(kPageHidden);
		break;
	case 0xB2:
		// TODO: Show the hidden page
		if (args[0] != kPageVram)
			return false;
		pageSelect(args[0]);
		break;
	case 0xB4:
		txtResetStyle();
		break;
	case 0xB5:
		txtSelectWindowFont();
		break;
	case 0xB6:
	case 0xB7:
		txtSetDefaultColors(args[0], args[1]);
		break;
	case 0xB8:
		txtPutsSymbols(_icpScript.getString(args[0]));
		break;
	case 0xBA:
		txtSetDefaultColors(args[0] & 15, args[0] >> 4);
		break;
	case 0xBE:
		result = strAppendSystem(args[0], args[1]);
		break;
	case 0xBF: {
		// Copy a string, and give the position after it
		const Common::String text = _icpScript.getString(args[1]);
		_icpScript.setString(args[0], text);
		result = args[0] + text.size() + 1;
		break;
	}
	case 0xC0:
		result = args[0] + _icpScript.getString(args[0]).size() + 1;
		break;
	case 0xC4:
		txtPushColors();
		break;
	case 0xC5:
		txtPopColors();
		break;
	case 0xC6:
		setColor(args[0], args[1]);
		break;
	case 0xC7: {
		byte to[kPackedPaletteSize], from[kPackedPaletteSize];
		palGetArgument(args[0], to);
		palGetArgument(args[1], from);
		palFade(to, from, args[2], args[3]);
		break;
	}
	case 0xC8:
		return msgSayRange(args[0], args[0], 0);
	case 0xC9:
		return msgSayRange(args[0], args[1], 0);
	case 0xCA:
		return msgSayRange(args[0], args[0], (int16)_icpScript.getCommonWord(kCommonPortrait));
	case 0xCB:
		return msgSayRange(args[0], args[1], (int16)_icpScript.getCommonWord(kCommonPortrait));
	case 0xCC:
		return msgSayRange(args[0], args[0], -1);
	case 0xCE:
		result = txtPrintSystem(args[0]);
		break;
	case 0xCF:
		result = heroIsFacing(kDirectionUp, kKeyUp);
		break;
	case 0xD0:
		result = heroIsFacing(kDirectionDown, kKeyDown);
		break;
	case 0xD1:
		heroStepBack();
		break;
	case 0xD2:
		itemAdd(args[0], args[1]);
		break;
	case 0xD3:
		goldAdd(args[0]);
		break;
	case 0xD4:
		goldSub(args[0]);
		break;
	case 0xD5:
		result = itemHaveWithFlags(args[0], args[1], args[2]);
		break;
	case 0xD6:
		partyHealAll();
		break;
	case 0xD7:
		result = partyGetMembers(args[0] != 0);
		break;
	case 0xD8:
		result = magicGetMenuMask();
		break;
	case 0xD9:
		result = partyChooseMember(args[0]);
		break;
	case 0xDA:
		partySyncFighters(args[0] != 0);
		break;
	case 0xDB:
		partySetMember(args[0], args[1] != 0);
		break;
	case 0xDC:
		strCapitalize(args[0]);
		break;
	case 0xDD:
		result = itemHaveUsable();
		break;
	case 0xDE:
		result = itemHaveSpecial();
		break;
	case 0xE0:
		settingsSave();
		break;
	case 0xE1:
		result = randomSpread(args[0]);
		break;
	case 0xE2:
		fightHideEffects();
		break;
	case 0xE3:
		result = fightShowTargets();
		break;
	case 0xE4:
		fightFlee();
		break;
	case 0xE5:
		fightCopyMap(args[0]);
		break;
	case 0xE6:
		mapRedrawObjects();
		break;
	case 0xE8:
		randomFillSeeded(args[0], args[1]);
		break;
	case 0xE9:
		result = saveFile(_icpScript.getString(args[0]), args[1], args[2], (args[3] << 16) | args[4]);
		break;
	case 0xEA:
		result = soundPlayEffect(args[0]);
		break;
	case 0xF4:
		soundPlayEffect(args[0]);
		soundWait();
		break;
	case 0xEC:
		logoShow(args[0]);
		break;
	case 0xED:
		titleEffectA(args[0]);
		break;
	case 0xEE:
		titleEffectB();
		break;
	case 0xEF:
		result = titleDrawStep(args[0], args[1] != 0);
		break;
	case 0xF0:
		// The argument is the exit code. The event is read at once, so that the script stops
		quitGame();
		pollEvents();
		break;
	case 0xF1:
		// Fatal error. The original first goes back to the text mode
		error("%s", _icpScript.getString(args[0]).c_str());
		break;
	case 0xF3:
		// The scripts check that they run with the right engine
		result = 0x1234;
		break;
	case 0xF5:
		screenShowFrom(args[0]);
		break;
	case 0xF6:
		boxOpenWindow(args[0], args[1], args[2], args[3], (int16)args[4]);
		break;
	case 0xF7:
		boxCloseWindow();
		break;
	case 0xFA:
	case 0xFB:
	case 0xFC:
	case 0xFD:
		itemReward(args[0], args[1], 8000 + (function - 0xFA) * 10);
		break;
	case 0xFF:
		result = isDosDeviceName(args[0]);
		break;
	case 0x101:
		itemReward(args[0], args[1], 8040);
		break;
	case 0x102:
		result = heroIsFacing(kDirectionLeft);
		break;
	case 0x103:
		result = heroIsFacing(kDirectionRight);
		break;
	case 0x104:
		fontLoadExtra(args[0]);
		break;
	case 0x105:
		fontFreeExtra();
		break;
	case 0x106:
		result = volOpenEntry(args[0], args[1]);
		break;
	case 0x107:
		// Close a file. Nothing to do, see volOpenEntry()
		break;
	case 0x108:
		fontUseExtra();
		break;
	case 0x109:
		_useExtraFont = false;
		break;
	case 0x1000:
	case 0x1001: {
		// Copy a part of a page, all of it or without the transparent pixels: offset in the VRAM and page, width in bytes, height, offset and page
		const Common::Point src(args[0] % 80 * 8, args[0] / 80);
		const Common::Point dst(args[4] % 80 * 8, args[4] / 80);
		copyArea(args[5], dst, args[1], Common::Rect(src.x, src.y, src.x + args[2] * 8, src.y + args[3]),
			function == 0x1001);
		break;
	}
	case 0x1005:
		// printf(format, ...)
		txtPuts(TextFormatter(_icpScript, args, 1).toString(args[0]));
		break;
	case 0x1007:
		// sprintf(destination, format, ...)
		result = TextFormatter(_icpScript, args, 2).format(args[0], args[1]);
		break;
	case 0xF8:
		backbufSwapOut();
		break;
	case 0xF9:
		backbufSwapIn();
		break;
	case 0xFE:
		mapStopWalk();
		break;
	default:
		return false;
	}

	return true;
}

} // End of namespace Xentar
