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


#ifndef XENTAR_ICPSCRIPT_H
#define XENTAR_ICPSCRIPT_H

#include "common/array.h"
#include "common/scummsys.h"
#include "common/str.h"

namespace Common {
class MemoryReadStream;
class SeekableReadStream;
}

namespace Xentar {

class VolumeManager;
class XentarEngine;

/** Variables that the scripts share with the engine */
enum CommonOffset {
	kCommonPlayIntro = 0x0008,	// byte
	kCommonUseRatedArt = 0x0009,	// byte, look for the uncensored volumes first
	kCommonLanguage = 0x0016,		// 'E', 'J'...
	kCommonCdVersion = 0x001A,
	kCommonNoFightsItem = 0x020E,	// byte
	kCommonDeferMusic = 0x0424,		// byte, the scripts play kCommonNextMusic later
	kCommonPicturePending = 0x023A,	// byte, see XentarEngine::picShowPending()
	kCommonSavedStart = 0x0032,		// first variable of a saved game
	kCommonFirstCompanion = 0x010C,	// byte, set when this companion is in the party
	kCommonSecondCompanion = 0x0133,
	kCommonNoEquip = 0x0296,			// byte
	kCommonStunnedHalf = 0x029C,	// byte, changes at each step while the hero can't walk
	kCommonNoSecondSpell = 0x0428,	// byte
	kCommonNoFightsSpell = 0x042E,	// byte
	kCommonItemCounts = 0x04EA,		// a byte for each item
	kCommonSpecialItems = 0x0552,	// 32 bits
	kCommonStunnedSteps = 0x0426,	// byte, steps during which the hero can't walk
	kCommonObjectsEnd = 0x07BA,		// near pointer to the end of the table of the objects of the map
	kCommonObjectCount = 0x07BC,
	kCommonMapViewX = 0x07BE,		// part of the map on the screen, in tiles
	kCommonMapViewY = 0x07C0,
	kCommonMapViewEndX = 0x07C2,
	kCommonMapViewEndY = 0x07C4,
	kCommonMapWidth = 0x07C6,
	kCommonMapHeight = 0x07C8,
	kCommonMapLeft = 0x07CA,		// limits of the part of the map that can be shown
	kCommonMapTop = 0x07CC,
	kCommonMapRight = 0x07CE,
	kCommonMapBottom = 0x07D0,
	kCommonSpellLevels = 0x0576,	// a byte for each of the 4 spells
	kCommonGold = 0x07D2,			// 32 bits
	kCommonLastTouched = 0x07E4,	// last object touched by the hero, or -1
	kCommonLastPlace = 0x07E6,		// last event of the place where the hero is, or -1
	kCommonRepelSteps = 0x07EC,		// steps before the monsters can attack again
	kCommonFightLimit = 0x07F0,		// a fight starts when kCommonFightCounter reaches it
	kCommonFightCounter = 0x07F2,
	kCommonScript = 0x07D8,			// running script, without the ones that it calls
	kCommonWalkSpeed = 0x07FE,		// from 0 (fast) to 9 (slow)
	kCommonCurrentSong = 0x07E8,	// music of the place
	kCommonFrameDelay = 0x0800,		// in ms, when the characters move
	kCommonFightSpeed = 0x0802,		// from 0 (fast) to 9 (slow)
	kCommonFightDelay = 0x0804,		// the same for the fights
	kCommonSaveOrder = 0x0806,		// of the list of saved games, 0 when it isn't sorted
	kCommonMusicVolume = 0x0808,	// from 1 to 9, a choice of the settings
	kCommonMessageFont = 0x080A,
	kCommonMusicEnabled = 0x080E,	// byte, a choice of the settings
	kCommonVoicesEnabled = 0x080F,	// byte, a choice of the settings
	kCommonEffectsEnabled = 0x0810,	// byte, a choice of the settings
	kCommon3dMode = 0x0811,			// the map is drawn in perspective, a choice of the settings
	kCommonStopAfterFight = 0x0812,	// byte, a choice of the settings
	kCommonSceneText = 0x081E,		// last message given by XentarEngine::msgGetScene()
	kCommonSystemText = 0x0A1E,		// last system message
	kCommonRepelText = 0x0A38,		// shown at the end of kCommonRepelSteps
	kCommonFormattedText = 0x0D7E,	// shown by the messages with @SS
	kCommonMenuText = 0x0B1E,		// lines of the next menu
	kCommonMenuItems = 0x0DE8,		// bytes, items of the last menu
	kCommonSaveName = 0x0DBE,		// name of the current saved game, without the extension
	kCommonAreaRects = 0x0DF8,		// parts of the screen that can be clicked: the map, then the panel
	kCommonCommandRects = 0x0E38,	// the next ones: commands under the panel
	kCommonWindowRects = 0x0E88,	// position of each line of the last window
	kCommonItems = 0x0F18,			// 8 bytes for each item, the flags first
	kCommonSavedSize = 0x1322,		// size of the variables of a saved game
	kCommonMenuSelection = 0x132A,	// item of the menu, or -1
	kCommonEvent = 0x132C,			// what happened to the hero, see XentarEngine::mainLoop(), or -1
	kCommonWalkKeys = 0x132E,		// arrows for the next step of the hero
	kCommonDirtyFlags = 0x1330,		// what has to be drawn again, see DirtyFlag
	kCommonMouseWalkKeys = 0x1334,	// the same, from a click on the map
	kCommonMouseWalkSteps = 0x1336,	// left for the mouse, or -1 to walk until something stops the hero
	kCommonPanelSelection = 0x1338,	// last selected area of the screen
	kCommonFightSelection = 0x133A,
	kCommonLastCommand = 0x133C,	// last selected command under the panel
	kCommonEnabledCommands = 0x133E,	// a bit for each area of kCommonAreaRects
	kCommonMenuX = 0x1340,			// position of the menus that open above the commands
	kCommonUsableItemFlag = 0x1348,	// of the items that the current place allows
	kCommonPlaceType = 0x1346,
	kCommonParagraphCount = 0x1328,	// of the last message
	kCommonSpeaker = 0x134A,		// speaker of the last message, from 0 to 7 when it has an animation
	kCommonForcedSpeaker = 0x134C,	// used instead of kCommonSpeaker, when it isn't 0
	kCommonSpeakerSlot = 0x134E,	// animation of the speaker
	kCommonPortrait = 0x1356,		// of the next messages, 0 when there is none
	kCommonSaveList = 0x1362,		// near pointer, see XentarEngine::saveListFiles()
	kCommonMap = 0x136A,
	kCommonFrame = 0x136C,			// see XentarEngine::uiSetFrame()
	kCommonSequence = 0x136E,
	kCommonEntranceShiftX = 0x1390,	// added to the position of the entrance, see XentarEngine::mapPlaceParty()
	kCommonEntranceShiftY = 0x1392,
	kCommonFightDirtyFlags = 0x1382,	// the same as kCommonDirtyFlags, during the fights
	kCommonDrawPage = 0x139C,		// see XentarEngine::pageSelect()
	kCommonMessageDuration = 0x13A0,	// in ms, or 0 to wait for the player
	kCommonMessageStep = 0x13A2,	// between the numbers of two messages
	kCommonEnemyType = 0x137C,
	kCommonKnowledge = 0x137E,		// of this type of enemy, up to 100. The scripts increase it after each fight
	kCommonFightTiles = 0x13A4,		// segment, see XentarEngine::layersDraw()
	kCommonFightShownTiles = 0x13A6,	// segment, the same tiles on the screen
	kCommonFightSequence = 0x13A8,	// near pointers
	kCommonFightMap = 0x13AA,
	kCommonFightMaxSpeed = 0x13B0,	// of all the fighters
	kCommonEnemies = 0x13B2,		// near pointer to all the units of a fight, the enemies first
	kCommonFighters = 0x13B4,		// the same, from the party
	kCommonFightEffects = 0x13BA,	// near pointer to the last 9 units
	kCommonEnemyStats = 0x13C2,		// near pointer, the same for all the enemies
	kCommonFightStats = 0x13C4,		// near pointer to the statistics of each fighter, see FighterStat
	kCommonCaster = 0x13D6,			// near pointer to the fighter whose spell is ready, or 0
	kCommonSpellTarget = 0x13D8,	// near pointer to a fighter, or 0 for all of them
	kCommonMenuEnabledItems = 0x13E4,	// near pointer to a bit array, used instead of the mask of the menu when it isn't 0
	kCommonViewX = 0x13E6,			// rectangle of the last picture
	kCommonViewY = 0x13E8,
	kCommonViewWidth = 0x13EA,
	kCommonViewHeight = 0x13EC,
	kCommonViewXBytes = 0x13EE,		// in groups of 8 pixels
	kCommonViewWidthBytes = 0x13F0,
	kCommonScenePalette = 0x13F8,	// see GphDecoder
	kCommonShownPalette = 0x1418,
	kCommonClock64 = 0x143E,		// counters at 64, 256 and 1024 Hz, see IcpScript::updateClocks()
	kCommonClock256 = 0x1440,
	kCommonClock1024 = 0x1442,
	kCommonAnimInterval = 0x1452,	// ticks between two frames of the animations
	kCommonHealedMember = 0x1454,	// chosen by the player: near pointer to a fighter, or 0 for all of them
	kCommonLinkedMessages = 0x1458,	// the messages that a script has put together in kCommonSystemText, then 0
	kCommonMessageSound = 0x1464,	// effect played with the next message, or before it with kWaitForSound
	kCommonMessagePortrait = 0x1466,	// given by the last message: 0 when it has none, or -1 to hide it
	kCommonPlaces = 0x146A,			// near pointer to the events of a script, or 0
	kCommonEnemiesLeft = 0x146C,	// found by XentarEngine::fightFindEnemy()
	kCommonMessageSounds = 0x146E,	// effects for the messages that start with a number and # or !
	kCommonScrollDelay = 0x1478,	// in ms, between two lines of a message with a voice, or 0 for the default one
	kCommonFastAnim = 0x1480,		// byte, the picture of the objects changes at each step
	kCommonHeroMoved = 0x148B,		// byte, set by the last step
	kCommonAnimSteps = 0x148E,		// byte, from 0 to 7
	kCommonAnimStep = 0x148F,		// byte, set when kCommonAnimSteps is back to 0
	kCommonAnimEnabled = 0x1490,	// byte
	kCommonNextMusic = 0x1364,
	kCommonAreaMusic = 0x14A5,		// byte
	kCommonGameLoaded = 0x1493,		// byte, set until the map of a saved game is ready
	kCommonHeroSearch = 0x1494,		// byte, set by Return on the map
	kCommonAnimPaused = 0x1495,		// byte, set on the map
	kCommonNoFadeIn = 0x1496,		// byte
	kCommonMessageFlags = 0x1497,	// byte, frames of messages already on the screen
	kCommonHeroLocked = 0x1498,		// byte, the hero ignores the arrows
	kCommonHeroStep = 0x1499,		// byte, set at each step of the hero
	kCommonHeroKeys = 0x149C,		// byte, arrows of the last step of the hero
	kCommonWaitRelease = 0x14A0,	// byte, wait for the release of the keys before the main loop
	kCommonNoFights = 0x14A1,		// byte
	kCommonFleeing = 0x149F,		// byte, set when the party flees
	kCommonNoPlaceEvent = 0x14A3,	// byte, no event when the hero doesn't move
	kCommonNoMapView = 0x14A4,		// byte, the view doesn't follow the hero
	kCommonNoFrame = 0x14A6,		// byte, the frame of the screen isn't drawn
	kCommonCodeWheelDone = 0x14A9,	// byte, set after a right answer
	kCommonVolQuiet = 0x14AC,		// byte, see VolumeManager::openEntry()
	kCommonSequenceTables = 0x14BC,	// 7 near pointers, see XentarEngine::mapInitObjects()
	kCommonHero = 0x14CA			// near pointer to the object moved by the arrows
};

/** Errors of the script interpreter, with the values of the original */
enum IcpError {
	kIcpErrorNone = 0,
	kIcpErrorNoFunction = 0x05,	// the call target isn't a function
	kIcpErrorTooManyScripts = 0x07,	// too many nested scripts
	kIcpErrorNoRoom = 0x13,		// the script or its data don't fit in memory
	kIcpErrorBadMagic = 0x40,	// bad signature or checksum
	kIcpErrorBadVersion = 0x41,
	kIcpErrorSyntax = 0x44,		// unexpected token in an expression
	kIcpErrorNoScript = 0x4B,
	kIcpErrorNoCodeRoom = 0x80,	// no memory left for the code of a nested script
	kIcpErrorNoDataRoom = 0x81,	// no memory left for its data
	kIcpErrorBadPc = 0x82,		// the script jumped out of its code
	kIcpErrorBadStatement = 0x83,
	kIcpErrorNoLocalsRoom = 0x84,	// the local variables don't fit in memory
	kIcpErrorBadOperand = 0x144
};

/**
 * Interpreter for the ICP scripts, which are compiled from a C-like language.
 *
 * The control flow is made of simple statements. The expressions keep the order
 * of the source code, and give the value that the statements use.
 *
 * For now it stops at the first function of the engine that isn't implemented.
 */
class IcpScript {
public:
	/** Buffers of the engine that the scripts can read, from a near pointer */
	enum {
		kDataSegment = 0x1000,	// for the near pointers
		kMapStart = 0x3000,
		kMapSize = 0x3000,
		kSequenceStart = kMapStart + kMapSize,
		kSequenceSize = 0x129C
	};

	IcpScript(XentarEngine *engine, VolumeManager &volumes);

	/**
	 * Run a script.
	 *
	 * @param script	entry of the ICP volume
	 * @param arg	argument given to the script
	 */
	IcpError run(uint script, uint16 arg);

	/** Run a script until its end while the current one waits, for the console. */
	IcpError runNested(uint script, uint16 arg);

	/** Position of the last error, relative to the start of the statement. */
	uint16 getErrorPos() const { return _errorPos; }

	uint16 nextRandom();
	/** @return a number from 0 to max */
	uint16 getRandom(uint16 max) { return ((uint32)nextRandom() * (max + 1)) >> 16; }

	/** Memory of the scripts, from a near pointer. */
	byte getByte(uint16 offset) const { return _data[offset]; }
	void setByte(uint16 offset, byte value) { _data[offset] = value; }

	/** Data that the scripts share with the engine. */
	byte *getCommonData(uint16 offset) { return _data + kCommonStart + offset; }

	/** Set a variable that the scripts share with the engine. */
	uint16 getWord(uint16 offset) const { return getByte(offset) | (getByte(offset + 1) << 8); }
	void setWord(uint16 offset, uint16 value) { setByte(offset, value & 0xFF); setByte(offset + 1, value >> 8); }
	/** Near pointer to a variable shared with the engine. */
	static uint16 getCommonPointer(uint16 offset) { return kCommonStart + offset; }
	uint16 getCommonWord(uint16 offset) const { return getWord(kCommonStart + offset); }
	void setString(uint16 offset, const Common::String &text);
	void setCommonVariable(uint16 offset, uint16 value);
	byte getCommonByte(uint16 offset) const { return _data[kCommonStart + offset]; }
	void setCommonByte(uint16 offset, byte value) { _data[kCommonStart + offset] = value; }

	/**
	 * Read data into the memory of the scripts.
	 *
	 * @return the number of bytes read
	 */
	uint32 loadData(Common::SeekableReadStream &stream, uint16 segment, uint16 offset, uint32 size);

	/**
	 * Allocate memory that the scripts can use.
	 *
	 * @return a near pointer
	 */
	uint16 nearAlloc(uint size);
	void nearFree(uint16 pointer);

	/** String from a near pointer of a script. */
	Common::String getString(uint16 offset) const;
	Common::String getCommonString(uint16 offset) const { return getString(kCommonStart + offset); }

private:
	enum {
		kCodeBufferSize = 0x7000,
		kCodeReserve = 0x80,	// kept free for the calls
		/** All the variables are in one segment, so that near pointers can be used on them */
		kDataSegmentSize = 0x10000,
		kCommonStart = 0x1000,	// variables shared by the scripts and the engine
		kDataStart = 0x8000,	// static variables, then stack
		kDataBufferSize = 0xA00,
		kDataReserve = 0x100,	// kept free for the stack
		kDataEnd = kDataStart + kDataBufferSize,
		kHeapStart = kDataEnd,	// for nearAlloc()
		kHeapEnd = kDataSegmentSize,
		kHeaderSize = 0x20,
		kCallFrameSize = 8,
		kMaxNestedScripts = 8,
		kValueSize = 12		// on the stack
	};

	/** Flags of a value */
	enum {
		kValueSigned = 0x01,
		kValueLoaded = 0x02,	// comes from a variable
		kValueNear = 0x04,		// alone, this is a near pointer
		kValueFar = 0x08,		// set with kValueNear for a far pointer
		kValueImmediate = 0x10,
		kValueTemporary = 0x20,	// result of an operator
		kValueConstant = kValueImmediate | kValueTemporary,	// not in a variable
		kValuePointerArray = 0x40,
		kValueArray = 0x80
	};

	/** Operand or result of an expression. On the stack, it takes 12 bytes. */
	struct Value {
		uint16 low;
		uint16 high;
		uint16 offset;		// address of the variable it comes from
		uint16 segment;
		byte size;
		byte elementSize;	// size without the pointer or the array
		byte flags;
		byte op;

		uint32 getLong() const { return low | ((uint32)high << 16); }
		void setLong(uint32 value) { low = value & 0xFFFF; high = value >> 16; }
	};

	/** Memory given by nearAlloc() */
	struct HeapBlock {
		uint start;
		uint size;
	};

	/** State of a script. These are offsets in the code buffer or in the data segment. */
	struct Context {
		uint16 header;		// start of the script
		uint16 debugTable;
		uint16 codeRoom;
		uint16 codeStart;	// the jump targets are relative to this
		uint16 codeEnd;
		uint16 pc;			// current statement
		uint16 callStackStart;	// the calls are at the end of the code buffer
		uint16 callStackTop;
		uint16 staticStart;	// static variables of the script
		uint16 staticEnd;
		uint16 dataRoom;
		uint16 frameArgs;	// size of the arguments of the current function
		uint16 frame;		// local variables of the current function
		uint16 sp;			// the stack grows upwards, after the static variables
		uint16 arg;
		uint16 includeNames;	// names of the source files
		uint16 includeIndex;	// current source file, 0xFFFF when there are no names
		uint16 line;
	};

	void initCommonVariables();
	void resetContext(uint16 arg);
	IcpError loadScript(uint script);
	void startScript();
	void callScript(uint script, uint16 arg);
	void chainScript(uint script, uint16 arg);
	IcpError readVolEntry(uint entry);
	void fixTownScript108(uint32 size);
	IcpError checkHeader();
	void initData();
	void initRelocNear(Common::MemoryReadStream &records, uint16 offset, uint count);

	IcpError execute();
	void mainLoop();
	void traceLine();
	void stop(IcpError error);
	void endScript();
	void setIntResult(int16 result);
	void setWordResult(uint16 result);
	void setPointerResult(uint16 segment, uint16 offset);

	// Statements
	void opExpression();
	void opIf();
	void opSwitch();
	void opGoto();
	void opShortGoto();
	void opEnter();
	void opReturn();
	void opClear();
	void opJumpIfTrue();
	void opJumpIfFalse();
	void opSkip();
	void opLine();
	void updateClocks();

	// Expressions
	void exprLoop(bool operandNext);
	bool parseOperand(bool &operandNext);
	bool parseOperator(bool &operandNext);
	void pushCallFrame(uint16 target);
	void pushArgument();
	void enterFunction();
	bool finishBuiltinCall();
	bool callBuiltin(byte number, uint16 args, uint argsSize);
	void callLibrary(byte number, uint16 args);
	uint16 stringLength(uint16 segment, uint16 offset) const;
	void callHost(uint16 args, uint argsSize);
	void reduceByPrecedence(byte nextToken);
	void reduceUntil(byte token);

	// Binary operators, between the left operand and the current value. The result
	// is the current value.
	void applyOperator(byte token);
	void applyBinary(uint index, Value &left);
	void applyCompare(uint index, const Value &left);
	void applyLogical(byte token, const Value &left);
	void opAdd(Value &left);
	void opSub(Value &left);
	void opMul(Value &left);
	void opDivMod(Value &left, bool modulo);
	void opShl(const Value &left);
	void opShr(const Value &left);
	void opRol(const Value &left);
	void opRor(const Value &left);
	void storeValue(Value &left);

	// Unary operators, on the current value
	void applyUnary();
	void applyPrefix(byte token);
	void opDereference();
	void opAddressOf();
	void opUnaryPlus();
	void opCast();
	void increment(Value &value, int16 delta);
	void applyIndex();

	/** Shift that multiplies an index by the size of what a pointer points to. */
	static uint getPointerShift(byte flags, byte elementSize);
	uint getShiftCount() const;
	bool absOperands(Value &left);
	void setBoolResult(bool result);

	// Values
	void pushOperand(byte token);
	static byte getTypeFlags(byte token);
	void typeFromToken(byte token);
	void loadValue(Value &value) const;
	void normalizeValue(Value &value) const;
	bool testValue(const Value &value) const;
	void pushByte(byte value);
	void pushUint16(uint16 value);
	void pushValue();
	Value popValue();
	Value readStackValue() const;
	void writeStackValue(const Value &value);
	const byte &getData(uint16 segment, uint16 offset) const;
	byte readData8(uint16 segment, uint16 offset) const;
	uint16 readData16(uint16 segment, uint16 offset) const;
	void writeData8(uint16 segment, uint16 offset, byte value);
	void writeData16(uint16 segment, uint16 offset, uint16 value);

	byte peekByte() const;
	byte fetchByte();
	uint16 fetchUint16();
	uint16 readCode16(uint16 offset) const;

	/** Address of size bytes of static variables. */
	byte *getStatic(uint16 offset, uint size);

	XentarEngine *_engine;
	VolumeManager &_volumes;
	Context _context;
	Common::Array<Context> _callers;	// scripts that wait for the end of the current one
	Common::Array<HeapBlock> _heap;	// in the order of the memory
	uint16 _pc;		// next byte to read in the code buffer
	uint16 _sp;		// first free byte of the stack
	Value _value;	// current value of the expression, then its result
	uint16 _result;	// value returned by the script
	bool _running;
	bool _linePending;
	IcpError _error;
	uint16 _errorPos;
	uint16 _randomSeed;
	byte _code[kCodeBufferSize];
	byte _data[kDataSegmentSize];
};

} // End of namespace Xentar

#endif
