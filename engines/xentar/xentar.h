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

#ifndef XENTAR_XENTAR_H
#define XENTAR_XENTAR_H

#include "audio/mixer.h"
#include "common/array.h"
#include "common/keyboard.h"
#include "common/queue.h"
#include "common/random.h"
#include "common/savefile.h"
#include "common/stack.h"
#include "common/str-array.h"
#include "engines/engine.h"
#include "graphics/managed_surface.h"
#include "graphics/screen.h"

#include "xentar/anim.h"
#include "xentar/font.h"
#include "xentar/gph.h"
#include "xentar/icpscript.h"
#include "xentar/text.h"
#include "xentar/vol.h"

namespace Xentar {

class MdpcDriver;
struct XentarGameDescription;
struct DemoMessage;

/** Where to draw */
enum Page {
	kPageVram = 0,
	kPageHidden = 1,	// second page of the VRAM
	kPageBack = 2,
	kPageBack2 = 3
};

/** Values of the keys for the scripts, see XentarEngine::inputPollKey(). Escape is 0x60 */
enum KeyValue {
	kKeyUp = 0x01,
	kKeyDown = 0x02,
	kKeyLeft = 0x04,
	kKeyRight = 0x08,
	kKeyArrows = 0x0F,
	kKeyReturn = 0x10,
	kKeySpace = 0x20
};

/** What XentarEngine::msgwinLayout() does */
enum WindowFlag {
	kWindowAbove = 1,	// the position is the bottom of the window
	kWindowInput = 2,	// a line has a field for a text: [     ]
	kWindowMarker = 4	// the same, but only the position of the line is needed
};

/** What XentarEngine::menuRun() does */
enum MenuFlag {
	kMenuHorizontal = 0x01,		// the left and right arrows move the selection
	kMenuVertical = 0x02,		// the same for the up and down ones
	kMenuCancel = 0x04,			// Escape, Space and the right button leave the menu
	kMenuCancelSelects = 0x08,	// they select like Return
	kMenuOtherArrows = 0x10,	// the arrows that don't move the selection leave the menu
	kMenuNoSelection = 0x20,	// there can be no item selected
	kMenuPollOnce = 0x40,		// don't wait
	kMenuLeaveOnChange = 0x80,
	kMenuNoFirstHighlight = 0x100
};

/** Values returned by menuRun() when a mouse button was used */
enum MenuClick {
	kMenuLeftClick = 0x100,
	kMenuRightClick = 0x200,
	kMenuMiddleClick = 0x400	// only on the map
};

/** What XentarEngine::msgPlaySound() has started */
enum MessageSound {
	kMessageSoundNone,
	kMessageSoundVoice,
	kMessageSoundEffect	// the player can't close the message before its end
};

/** For XentarEngine::txtPutsAligned(). The text is on the left when it's 0 */
enum TextAlign {
	kAlignCenter = 1,
	kAlignRight = 2,
	kAlignClear = 4		// also draw the background on both sides
};

/** Parts of the screen to draw again */
enum DirtyFlag {
	kDirtyMoves = 0x01,		// objects that moved
	kDirtyObjects = 0x02,
	kDirtyScroll = 0x04,	// the hero moved
	kDirtyView = 0x08,		// the party is somewhere else
	kDirtyTiles = 0x10,		// another map
	kDirtyScreen = 0x20,	// everything, with the frame and the palette
	kDirtyStatus = 0x40,	// status panel
	kDirtyPivot = 0x80,		// the 3D view turns
	kDirty3dView = 0x100
};


/** A setting that the original keeps in KX.CFG, and an option of ScummVM */
struct Setting {
	const char *configOption;
	const char *label;
	const char *tooltip;
	uint16 variable;	// common variable
	bool isByte;
	int defaultValue;
	const char *values[11];	// names of the values from 0, then nullptr
};

extern const Setting kSettings[];
/** @return the value of a setting in a domain of the configuration, or its default value */
int settingGet(const Setting &setting, const Common::String &domain);

class XentarEngine : public Engine {
	friend class Debugger;
public:
	XentarEngine(OSystem *syst, const XentarGameDescription *gameDesc);
	~XentarEngine() override;

	Common::Error run() override;
	bool hasFeature(EngineFeature f) const override;
	bool canSaveAutosaveCurrently() override;
	Common::Error saveGameState(int slot, const Common::String &desc, bool isAutosave = false) override;
	void syncSoundSettings() override;

	void formatNumber(uint16 number);
	bool callHostFunction(uint16 function, const Common::Array<uint16> &args, uint16 &result);
	Common::Array<byte> *getFarBlock(uint16 segment);
	void scriptCalled(uint script);
	void saveGetPicture(Graphics::Surface &picture);

	uint16 getTicks() const;
	uint16 getAnimInterval() const { return _icpScript.getCommonWord(kCommonAnimInterval); }
	bool isAnimEnabled() const { return _icpScript.getCommonByte(kCommonAnimEnabled) != 0; }
	bool isAnimPaused() const { return _icpScript.getCommonByte(kCommonAnimPaused) != 0; }
	void gameIdle();
	void setColor(uint index, uint16 color);
	void copyArea(uint dstPage, const Common::Point &dst, uint srcPage, const Common::Rect &src, bool masked = false);

private:
	const XentarGameDescription *_gameDescription;
	VolumeManager _volumes;
	GphDecoder _gph;
	bool _gphHeaderOnly;	// load the palette and the position of the pictures, but don't draw them
	IcpScript _icpScript;
	TextBank _systemTexts;
	TextBank _scriptTexts;
	bool _scriptHasTexts;	// the voices of a script need its texts
	Graphics::Screen *_screen;
	Graphics::ManagedSurface _hiddenPage;
	Graphics::ManagedSurface _backBuffers[2];
	uint _backBuffer;		// which one of the back buffers is used
	Graphics::ManagedSurface _swappedBuffer;
	Graphics::ManagedSurface _saveBackground;	// screen before the menu of the saved games
	int _startSlot;					// saved game to load at the start, or -1
	bool _isInMainLoop;
	bool _isStartHidden;			// the screen stays black until this saved game appears
	Graphics::Surface _savePicture;		// for the next saved game
	Common::String _saveDescription;
	Common::RandomSource _random;
	uint _dimChannel;

	uint _drawPage;
	uint _vramPage;			// last one of the VRAM pages that was used
	Common::Stack<byte> _pages;
	uint _animSet;			// animations of the last picture from kVolPic1 to kVolPic4
	AnimPlayer _anims;
	Common::Rect _titleRect;
	uint32 _lastFrame;
	MdpcDriver *_mdpc;		// null without music
	int _loadedSong;		// never the real number: 0, or -1 when musicChange() has to stop the music for song 0
	enum JingleVolume {
		kJingleVolumeNone,
		kJingleVolumeSet,		// the jingle is louder than the music
		kJingleVolumeRestore	// musicChange() has to restore the volume
	};
	byte _jingleVolume;
	byte _songStack[8];
	uint _songStackPos;
	byte _songStackWaits;	// a bit for each one: musicPop() waits for the end of the music
	Audio::SoundHandle _soundHandle;	// sound effect or voice
	bool _isSoundStarted;				// until something notices its end

	enum {
		kTrailSize = 11,
		kMapViewWidth = 36,		// part of the map on the screen, in tiles
		kMapViewHeight = 15
	};

	/** Last positions of the hero, for the companions */
	struct TrailStep {
		byte direction;
		uint16 x;
		uint16 y;
	};

	TrailStep _partyTrail[kTrailSize];
	bool _isNewView;
	uint32 _lastStepTime;
	uint16 _shownTiles[kMapViewHeight][kMapViewWidth];
	Graphics::ManagedSurface _mapTiles;
	Graphics::ManagedSurface _map3dTiles;	// _mapTiles in perspective
	int _mapPivot;							// of the 3D view, see map.h
	enum {
		kWalkPathMax = 64
	};
	byte _walkPath[kWalkPathMax + 1];		// to the place clicked by the player, see XentarEngine::mapFindPath()
	uint _walkPathPos;
	Graphics::ManagedSurface _mapView;

	Common::Point _textCursor;
	Common::Rect _textWindow;
	uint _textStyle;
	bool _useBiosFont;
	Common::Array<byte> _biosFont;
	byte _textColor;
	byte _textBackground;
	byte _textShadowColor;
	MessageFont _extraFont;
	bool _useExtraFont;
	byte _boxColor;
	enum {
		kColorStackSize = 8,
		kMaxWindows = 16,
		kMaxSavedViews = 4,
		kMaxFarBlocks = 4
	};

	Common::FixedStack<byte, kColorStackSize> _textColors;
	Common::FixedStack<byte, kColorStackSize> _textBackgrounds;
	Common::FixedStack<Common::Point, kColorStackSize> _textCursors;

	/** What was behind a window */
	struct SavedArea {
		Common::Point pos;
		Graphics::ManagedSurface surface;
	};

	SavedArea _savedAreas[kMaxWindows];
	uint _openWindows;
	Graphics::ManagedSurface _savedViews[kMaxSavedViews];
	Common::Array<byte> _farBlocks[kMaxFarBlocks];
	Common::Point _windowField;
	uint _windowFieldWidth;
	bool _windowFixedWidth;
	int _shownPortrait;
	bool _insertMode;

	Common::Queue<Common::KeyState> _keys;
	uint32 _heldKeys;
	byte _modifiers;
	bool _keyboardUsed;		// a key was pressed or released since inputFlush()
	uint _leftClicks;
	uint _rightClicks;
	uint _middleClicks;
	Common::Point _mousePos;
	Common::Rect _mouseRange;
	Common::Point _leftClickPos;
	Common::Point _rightClickPos;
	uint16 _mouseStates;

	uint16 _menuItems;
	uint _menuFlags;
	uint16 _menuEnabled;
	uint16 _menuHighlighted;

	/** Upload 16 packed colors. */
	void setPalette16(const byte *palette);
	void setUnpackedPalette(const byte *palette);
	void palSetCurrent();
	void palGetArgument(uint16 argument, byte *palette) const;
	void palFade(const byte *to, const byte *from, uint step, uint delay);
	void palFadeIn();
	void palFadeOut();
	bool palDimRotate(byte *palette, uint amount);

	void idle();
	void delay(uint duration);
	void timerSet(uint16 timer, uint duration);
	bool timerIsElapsed(uint16 timer) const;
	void waitVRetrace();

	void handleKey(const Common::KeyState &state, bool pressed);
	void pollEvents();
	byte inputPollKey();
	void inputFlush();
	Common::KeyState inputWaitKeyBlink(const Common::Rect &cursor);
	bool inputEditKey(const Common::KeyState &key, Common::String &line, uint &cursor);
	uint takeClicks(uint &clicks);
	uint inputGet();
	void inputWaitRelease();
	void inputWaitAny();
	uint inputWaitTimeout(uint duration);
	byte inputPollChar();
	void mouseSetPos(const Common::Point &pos);
	void mouseSetRange(const Common::Rect &range);

	void mouseShow();
	void mouseHide();
	void mouseSaveState();
	void cursorHide();
	void cursorRestore();

	Common::Rect getScriptRect(uint16 rects, int index) const;
	int rectFindInList(const Common::Point &pos, uint16 rects) const;
	void rectCenter(int index, uint16 rects);
	bool menuIsItemEnabled(uint16 mask, int item) const;
	int menuGetSelection() const;
	void menuDrawHighlight();
	void menuSetSelection(int item);
	int menuNextEnabled(byte direction, bool aligned) const;
	int menuMoveSelection(byte direction) const;
	uint menuRun(uint16 items, uint flags, uint16 enabled, uint16 highlighted, int first);
	int menuRunOpen(uint flags, uint16 enabled);
	uint16 strAppendSystem(uint16 dst, uint message);
	void menuBuildFromTexts(uint first, uint last, uint step, int marked);
	void msgwinPrint(uint16 enabled);
	int menuChoose(uint first, uint last, uint step, uint16 enabled, int marked);
	int menuChooseColumn(uint message, uint count);
	uint16 menuBuildItems(uint first, uint last, uint16 shownFlags, uint16 enabledFlags, uint type, uint16 disabled);
	int menuItemList(uint first, uint last, uint16 shownFlags, uint16 enabledFlags, uint type, uint16 disabled);

	void picDraw(uint picture, PaletteMode paletteMode = kPaletteShow);
	void picShow(int picture);
	void picShowPending();
	void sceneSetBackground(uint picture);
	void picShowOver(uint picture);
	void uiSetFrame(uint frame);
	void animLoad(uint gphVolume, uint animVolume, uint entry);
	void pageSelect(uint page);
	void pagePush(uint page);
	void pagePop();
	Graphics::ManagedSurface &getPage(uint page);
	void screenClear();
	void screenDissolve(const Common::Rect &rect);
	void screenDissolveView();
	void mapDissolveView();
	void screenShowFrom(uint16 offset);
	void backbufClear();
	void backbufSwapOut();
	void backbufSwapIn();
	uint16 backbufSaveView();
	void backbufRestoreView(uint16 view);
	uint16 farAlloc(uint32 size);
	void farFree(uint16 segment);

	void boxFillRect(int x, int y, int width, int height, byte color);
	void boxInvert(Common::Rect rect, byte color);
	void boxDrawFrame(int left, int top, int right, int bottom, uint thickness);
	void boxDrawFrameShadow(int left, int top, int right, int bottom, uint shadow);
	void boxOpenWindow(int x, int y, int width, int height, int color);
	void boxCloseWindow();
	void txtSetFgBg(byte color, byte background);
	void txtSetDefaultColors(byte color, byte background);
	void txtLoadBiosFont();
	void txtPushColors();
	void txtPopColors();
	void txtResetStyle();
	void txtSetProportional();
	void txtSelectWindowFont();
	void fontLoadExtra(uint font);
	void fontFreeExtra();
	void fontUseExtra();
	void txtPushCursor();
	void txtPopCursor();
	void txtSetWindow(int x, int y, int width, int height);
	void txtFormFeed();
	void txtClearRun(int width);
	void txtClearSpan(int width, bool keepCursor);
	void txtPuts(const Common::String &text);
	void txtPutsAligned(const Common::String &text, int width, uint align);
	void txtPutsSymbols(const Common::String &text);
	uint txtPrintSystem(uint message);
	int txtInputLine(const Common::Point &pos, uint16 text, uint maxLength, uint width);

	const char *msgAddText(Common::String &dst, const char *src, char last);
	uint msgAddName(Common::String &dst, const char *code, bool keepPrefix);
	void msgFormat(TextBank &texts, uint message, Common::StringArray &paragraphs);
	uint16 msgGetText(TextBank &texts, uint message, uint16 variable, uint size);
	uint16 msgGetSystem(uint message);
	uint16 msgGetScene(uint message);
	uint16 msgwinLayout(int x, int y, uint16 text, uint16 enabled, uint16 rects, uint flags);
	void msgShowWait(uint message);
	int msgAsk(uint message, uint16 enabled);
	int msgInputString(int x, int y, uint message, uint16 text, uint maxLength);
	void strCapitalize(uint16 text);
	void msgStartSpeaker();
	MessageSound msgPlaySound(uint message);
	void msgEffectWipe(const Graphics::ManagedSurface &text);
	void msgEffectClear();
	void msgDrawFrame(int portrait);
	void msgDrawArrows(uint16 arrows, uint enabled, bool window);
	void msgScroll(const Graphics::ManagedSurface &text, const Common::Rect &rect, uint &line, int step);
	void msgShowPage(uint16 text, const MessageFont &font, const Common::Rect &rect, uint16 arrows, bool window, uint message);
	void msgShow(uint message, const MessageFont &font, int portrait);
	bool msgSayRange(uint first, uint last, int portrait);

	struct Sparkle;
	bool plotPixel(int x, int y, byte color);
	void sparklePlot(Sparkle &sparkle, byte color);
	void sparkleStart(Sparkle &sparkle);
	void sparkleMove(Sparkle &sparkle);
	void sparklesUpdate(Sparkle *sparkles, uint count);
	void logoShow(uint duration);
	void titleEffectA(uint16 rect);
	void titleEffectB();
	void titleEffect(bool clear);
	void copyRows(uint dstRow, uint srcRow, uint count);
	uint16 titleDrawStep(uint16 rows, bool hide);
	uint titleDrawLines(const uint16 *rows, bool hide);

	bool isDemo() const;
	void demoRun();
	void demoTitle();
	void demoOpening();
	void demoWelcome();
	void demoStory();
	void demoEnd();
	void demoPicture(uint picture, const DemoMessage *messages);
	void demoShowMessage(const DemoMessage &message);
	void demoWait(uint duration, uint16 anims);
	void demoSetAnims(uint16 anims, bool start);
	void demoPlayAnim(uint anim);
	void demoPlayVoice(uint volume, uint entry);
	void demoWalk(uint number, const DemoMessage *messages);
	void demoDrawParty();
	bool demoStep(byte keys);
	void demoScrollView();
	
	bool gphLoadDraw(uint volume, uint entry, PaletteMode paletteMode = kPaletteShow);

	uint16 mapGetObject(uint index) const;
	uint16 mapGetObjectSequence(uint16 object) const;
	void mapLoad(uint map);
	void mapUnpack(Common::SeekableReadStream &stream);
	void sequenceLoad(uint sequence);
	void mapInitObjects();
	uint16 getSequenceTable(uint index) const;
	void mapHideObject(uint index);
	void mapShowObject(uint index);
	void mapSetObjectMode(uint index, byte mode);
	void mapRedraw();
	void mapPlaceParty(uint entrance, bool keepPosition = false);
	void mapCopyTiles(const Common::Rect &src, uint x, uint y);
	void partyResetTrail();
	void mapUpdateViewEnd();
	void mapResetView();
	void mapDrawTiles();
	bool mapIs3d() const { return _icpScript.getCommonByte(kCommon3dMode) != 0; }
	int map3dGetX(int x, int y, int pivot) const;
	int map3dGetPivot() const;
	void map3dToggle();
	void map3dDraw();
	void mapPrepareView();
	void mapDrawObjects();
	void mapDrawObject(uint16 object);
	Common::Point mapGetObjectPosition(uint16 object) const;
	void mapCopyView(uint page);
	void mapScrollLeft();
	void mapScrollRight();
	void mapScrollView();
	byte *layersGet(uint16 variable, uint size);
	void layersDraw(const Common::Point &pos, uint width, uint height);
	void mapAddObject(byte *tiles, uint16 object);
	void mapRedrawObjects();
	void screenUpdate();
	void screenUpdateMoves();
	bool heroIsFacing(byte direction, byte key = 0) const;
	void heroStepBack();
	void screenUpdateParts(uint flags);
	void setDirtyFlags(uint flags);

	uint16 mainLoop();
	bool mainLoopHasEvent() const;
	bool mainLoopStep();
	void mainLoopInput();
	void mapStopWalk();
	void mapClearPath();
	void mapHandleClick(uint buttons);
	uint mapScreenToColumn(const Common::Point &pos) const;
	void mapWalkTo(uint column, uint row);
	uint mapGetCellCost(uint column, uint row) const;
	bool mapIsHeroAt(uint column, uint row) const;
	void mapFindPath(uint column, uint row, byte lastStep);
	void mapBuildPath(const Common::Array<byte> &cells, const int *offsets, uint cell, uint distance, byte lastStep);
	void mapForgetEvents();
	uint16 mapUpdateObjects();
	bool mapEndMove(uint16 object);
	void mapMoveObject(uint16 object);
	void mapMoveHero(uint16 object);
	bool mapIsInLimits(uint16 object, uint direction) const;
	bool mapIsBlocked(uint16 object) const;
	int mapFindTouched(uint16 object) const;
	bool mapTryMove(uint16 object, int dx, int dy);
	void mapEndStep(uint16 object, byte keys);
	bool mapMoveStraight(uint16 object, uint direction);
	bool mapMoveDiagonal(uint16 object, uint vertical, uint horizontal);
	bool mapMoveKeys(uint16 object, byte keys);
	uint16 mapGetPlaceEvent(uint16 object) const;
	uint16 mapFindPlace(uint x, uint y, byte directions) const;
	uint16 mapFindZone() const;
	void mapCheckPlace(uint16 object);
	void mapCheckEvents(uint16 object);

	void statusSetTextColors();
	void statusDrawPanel();
	void statusDrawMember(uint16 member);
	void statusDrawGaugeSize(uint16 member);
	void statusDrawAttackGauge(uint16 member);
	void statusDrawTarget(uint16 member);
	void statusDrawTactic(uint16 member);
	void statusDrawHp(uint16 member);
	void statusDrawBar(int x, int y, int width, int height, int length, int maxLength, byte color);
	void statusDrawScaledBar(int x, int y, int width, int length, int maxLength, byte color, byte halfColor, byte noneColor, int height);
	void statusDrawMp(uint16 member);
	void statusDrawGold();
	void goldAdd(uint amount);
	void goldSub(uint amount);
	void partyHealAll();
	int partyChooseMember(uint16 enabled);
	void memberChooseGauge(uint16 member);
	void memberChooseTactic(uint16 member);
	void memberChooseTarget(uint16 member);
	void statusDrawCommands();
	void statusDrawFightCommands();
	void statusDrawCommandLine(uint firstMessage, uint count);
	bool itemHaveWithFlags(uint first, uint last, uint16 flags) const;
	uint magicGetMenuMask() const;
	bool itemHaveUsable() const;
	bool itemHaveSpecial() const;
	void itemUseOne(uint item);
	void itemAdd(uint item, uint count);
	void itemReward(uint item, uint count, uint message);
	uint partyGetMembers(bool hurtOnly) const;
	void partySyncFighters(bool toParty);
	void partySetMember(uint index, bool present);

	void fightDrawEnemyBars(uint16 mask);
	void fightHideEffects();
	void fightAddFighter(byte *tiles, uint16 fighter);
	void fightDrawNumbers();
	void fightDrawParty();
	void fightDrawScreen();
	uint fightShowTargets();
	void fightFlee();
	void fightCopyMap(uint16 rect);
	bool fightIsPartyDying() const;
	void fightAnimate(uint16 fighter, uint anim, uint last);
	void fightWait(uint16 fighter);
	void fightChangeFlags(uint16 fighter, uint16 clear, uint16 set);
	bool fightCountDown(uint16 counter);
	void fightDoAction(uint16 fighter, uint16 member);
	void fightDoTurn(uint16 fighter, uint16 member);
	uint16 fightGetStats(uint16 fighter) const;
	uint16 fightFindEnemy(uint strategy);
	uint16 fightFindMember();
	uint16 randomSpread(uint16 value);
	bool fightFillGauge(uint16 fighter, uint16 member);
	bool fightEnemyWait(uint16 enemy);
	void fightAttack(uint16 fighter, uint16 target);
	void fightDamage(uint16 fighter, int16 damage);
	bool fightIsEnemyCasting() const;
	bool fightNeedsHeal();
	bool fightChooseSpell(uint16 enemy);
	bool fightChooseSpellTarget();
	uint fightDoRound();
	uint fightRun();

	uint saveListFiles();
	static uint32 saveGetDate(Common::InSaveFile &file);
	void saveTakePicture();
	int saveDialog(bool isSaving);
	int saveChooseCommand(int choice, int first, bool &isCancelled);
	uint saveChooseEntry();
	uint saveCheckHeader(uint16 segment);
	void saveWriteHeader(uint16 segment);
	uint32 saveFile(const Common::String &name, uint16 segment, uint16 offset, uint32 size, const Common::String *autosaveName = nullptr);
	uint saveDelete(const Common::String &name);
	void settingsLoad();
	void settingsSave();
	Common::String saveGetFreeName() const;
	static bool isSaveName(const Common::String &name);
	static Common::String getSaveFileName(const Common::String &name);
	bool fileExists(const Common::String &name) const;
	bool saveIsBefore(uint16 entry, bool byDate) const;
	void saveSortList(uint16 list, uint count, uint order);

	void musicInit();
	void musicMarkStopped();
	void musicSetCurrent(int song);
	int musicLoad(int song);
	void musicChange(int song);
	void musicPlay(int song);
	void musicPlayFade(int song, uint speed);
	void musicStop();
	void musicFadeOut(uint speed);
	void musicFadeOutSlow();
	void musicWaitFade();
	void musicApplyVolume();
	void musicPushEx(int song, bool wait);
	void musicPush(int song);
	void musicPop();
	void musicPlayBattle();
	void musicPlayArea(int song);
	void musicPlayJingle(int song, bool push);

	uint soundGetMusicVolume() const;
	int soundGetMixerVolume(uint volume) const;
	void soundSaveSettings();
	void soundStop();
	bool soundIsPlaying();
	void soundWait();
	bool soundPlayEffect(uint effect);
	void soundPlay(Common::SeekableReadStream &file, Audio::Mixer::SoundType type);
	bool soundPlayVoice(uint message);

	void randomFillSeeded(uint16 values, uint16 seed);
	uint16 volOpenEntry(uint volume, uint entry);
	uint isDosDeviceName(uint16 name);
	void pathSetExtension(uint16 dst, uint16 src, uint16 extension);
	uint32 loadFile(const Common::String &name, uint16 segment, uint16 offset, uint16 position, uint32 size);
	uint32 loadData(Common::SeekableReadStream &stream, uint16 segment, uint16 offset, uint32 size);
	uint16 volLoad(uint16 segment, uint16 offset, uint volume, uint entry);
	bool textLoadForScript(uint script);
	void icpRunScript(uint script, uint16 arg);
};

} // End of namespace Xentar

#endif
