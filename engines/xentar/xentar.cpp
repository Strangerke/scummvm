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

#include "common/ptr.h"
#include "common/stream.h"
#include "common/config-manager.h"
#include "engines/util.h"

#include "xentar/detection.h"
#include "xentar/debugger.h"
#include "xentar/mdpc.h"
#include "xentar/xentar.h"

namespace Xentar {

enum {
	kScriptNewGame = 0x39,
	kScriptSavedGames = 0x92
};

XentarEngine::XentarEngine(OSystem *syst, const XentarGameDescription *gameDesc) :
	Engine(syst), _gameDescription(gameDesc), _volumes((gameDesc->desc.flags & ADGF_DEMO) != 0),
	_icpScript(this, _volumes), _scriptHasTexts(false), _screen(nullptr),
	_gph(_icpScript.getCommonData(kCommonScenePalette), _icpScript.getCommonData(kCommonShownPalette)),
	_gphHeaderOnly(false), _random("xentar"), _backBuffer(0), _dimChannel(0), _drawPage(kPageVram), _vramPage(kPageVram),
	_animSet(0), _anims(this), _lastFrame(0), _mdpc(nullptr), _loadedSong(0), _jingleVolume(kJingleVolumeNone), _songStack(), _songStackPos(0), _songStackWaits(0), _isSoundStarted(false), _partyTrail(), _isNewView(false), _mapPivot(0), _lastStepTime(0), _shownTiles(), _textWindow(640, 400), _textStyle(0), _useBiosFont(false), _textColor(7), _textBackground(0), _textShadowColor(0), _useExtraFont(false), _boxColor(7),
	_openWindows(0), _windowFieldWidth(0), _windowFixedWidth(false), _shownPortrait(-1), _insertMode(false),
	_heldKeys(0), _modifiers(0), _keyboardUsed(false), _leftClicks(0), _rightClicks(0), _middleClicks(0), _walkPath(), _walkPathPos(0),
	_mouseRange(640, 400), _mouseStates(0), _menuItems(0), _menuFlags(0), _menuEnabled(0), _menuHighlighted(0), _startSlot(-1), _isInMainLoop(false), _isStartHidden(false) {
}

XentarEngine::~XentarEngine() {
	delete _mdpc;
	delete _screen;
	_savePicture.free();
}

bool XentarEngine::hasFeature(EngineFeature f) const {
	return f == kSupportsReturnToLauncher;
}

static void convertColor(const byte *color, byte *rgb) {
	// The original shifts the 4-bit components by 2 to get the 6 bits of the VGA
	const byte r = (color[0] >> 4) << 2;
	const byte g = (color[1] & 15) << 2;
	const byte b = (color[0] & 15) << 2;

	rgb[0] = (r << 2) | (r >> 4);
	rgb[1] = (g << 2) | (g >> 4);
	rgb[2] = (b << 2) | (b >> 4);
}

void XentarEngine::setPalette16(const byte *palette) {
	byte rgb[kPaletteColors * 3];

	for (int i = 0; i < kPaletteColors; ++i)
		convertColor(palette + i * 2, rgb + i * 3);

	_screen->setPalette(rgb, 0, kPaletteColors);
}

// ICP host function 0xC6
// Change a color, given as two bytes like in the pictures.
void XentarEngine::setColor(uint index, uint16 color) {
	const byte packed[2] = { (byte)(color & 0xFF), (byte)(color >> 8) };
	byte rgb[3];

	convertColor(packed, rgb);
	_screen->setPalette(rgb, index & 15, 1);
}

// ICP host function 0x53
// Draw the first picture of a GPH file.
bool XentarEngine::gphLoadDraw(uint volume, uint entry, PaletteMode paletteMode) {
	Common::ScopedPtr<Common::SeekableReadStream> gph(_volumes.load(volume, entry, _icpScript.getCommonByte(kCommonUseRatedArt) != 0));
	if (!gph)
		return false;

	// TODO: Hide the mouse cursor
	if (_gph.getImage(1, *gph, paletteMode))
		setPalette16(_gph.getShownPalette());

	if (!_gphHeaderOnly) {
		_gph.decode(*gph, *getPage(_drawPage).surfacePtr());
		if (_drawPage == kPageVram)
			_screen->addDirtyRect(Common::Rect(_screen->w, _screen->h));
	}

	const Common::Rect &rect = _gph.getRect();
	_icpScript.setCommonVariable(kCommonViewX, rect.left);
	_icpScript.setCommonVariable(kCommonViewY, rect.top);
	_icpScript.setCommonVariable(kCommonViewWidth, rect.width());
	_icpScript.setCommonVariable(kCommonViewHeight, rect.height());
	_icpScript.setCommonVariable(kCommonViewXBytes, rect.left / 8);
	_icpScript.setCommonVariable(kCommonViewWidthBytes, rect.width() / 8);

	return true;
}

bool XentarEngine::textLoadForScript(uint script) {
	_scriptHasTexts = _scriptTexts.open(_volumes, script);
	return _scriptHasTexts;
}

// Called before a script runs another one
void XentarEngine::scriptCalled(uint script) {
	switch (script) {
	case kScriptNewGame:
		setTotalPlayTime(0);
		_saveDescription.clear();
		break;
	case kScriptSavedGames:
		saveTakePicture();
		break;
	default:
		break;
	}
}

void XentarEngine::icpRunScript(uint script, uint16 arg) {
	textLoadForScript(script);
	_icpScript.setCommonVariable(kCommonScript, script);

	const IcpError result = _icpScript.run(script, arg);

	// TODO: Run script 0x9A before stopping
	if (result != kIcpErrorNone)
		error("ICP Execution Error %XH at %4XH in script %02X", result, _icpScript.getErrorPos(), script);
}

// The scripts find the delays from the speeds, when a game starts or when it's restored
void XentarEngine::settingsLoad() {
	for (const Setting *setting = kSettings; setting->configOption; ++setting) {
		const int value = settingGet(*setting, ConfMan.getActiveDomainName());
		if (setting->isByte)
			_icpScript.setCommonByte(setting->variable, value);
		else
			_icpScript.setCommonVariable(setting->variable, value);
	}
}

// ICP host function 0xE0
// Save the settings of the System command. The original writes them in KX.CFG.
// TODO: Save the settings of the music, the voices and the sound effects
void XentarEngine::settingsSave() {
	for (const Setting *setting = kSettings; setting->configOption; ++setting) {
		const int value = setting->isByte ? _icpScript.getCommonByte(setting->variable) : _icpScript.getCommonWord(setting->variable);
		ConfMan.setInt(setting->configOption, value);
	}
	ConfMan.flushToDisk();
}

Common::Error XentarEngine::run() {
	if (_gameDescription->desc.flags & ADGF_DEMO) {
		// TODO: The demo has no script, its sequence is in the executable
		GUIErrorMessage("STUB: The demo isn't supported yet");
		return Common::kNoError;
	}

	setDebugger(new Debugger(this));

	initGraphics(640, 400);
	_screen = new Graphics::Screen();
	_hiddenPage.create(640, 400, Graphics::PixelFormat::createFormatCLUT8());
	_mapTiles.create(kMapViewWidth * 16, kMapViewHeight * 16, Graphics::PixelFormat::createFormatCLUT8());
	_map3dTiles.create(_mapTiles.w, _mapTiles.h, Graphics::PixelFormat::createFormatCLUT8());
	_mapView.create(_mapTiles.w, _mapTiles.h, Graphics::PixelFormat::createFormatCLUT8());
	for (uint i = 0; i < ARRAYSIZE(_backBuffers); ++i)
		_backBuffers[i].create(640, 400, Graphics::PixelFormat::createFormatCLUT8());

	settingsLoad();
	// TODO: Take the volume from the options
	_icpScript.setCommonVariable(kCommonMusicVolume, 5);
	musicInit();
	musicApplyVolume();
	// TODO: Set the other shared variables that depend on the configuration, such as the language

	// The CD version checks that a file of the CD is there
	_icpScript.setCommonVariable(kCommonCdVersion, (_gameDescription->features & GF_CD) ? 1 : 0);

	// CHECKME: The original floppy is using a code wheel protection
	_icpScript.setCommonVariable(kCommonCodeWheelDone, 1);

	_systemTexts.open(_volumes, 0x88);
	txtLoadBiosFont();

	// Without the intro, the script of the title comes first. It restores the game as if the player chose it
	if (ConfMan.hasKey("save_slot"))
		_startSlot = ConfMan.getInt("save_slot");
	if (_startSlot >= 0) {
		_icpScript.setCommonByte(kCommonPlayIntro, 0);
		_isStartHidden = true;
	}

	icpRunScript(0x8A, 0);

	while (!shouldQuit())
		waitVRetrace();

	return Common::kNoError;
}

} // End of namespace Xentar
