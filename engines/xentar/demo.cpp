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

#include "xentar/map.h"
#include "xentar/xentar.h"

namespace Xentar {

// The demo is another program. It has no scripts, and plays this sequence again and again

enum {
	kDemoFirstOpening = 304,
	kDemoMapFrame = 386,
	kDemoTitle = 390,
	kDemoFirstOpeningText = 393,
	kDemoFirstText = 412,

	kDemoVoicesStory = 0,
	kDemoVoicesOpening = 1,

	kDemoAllAnims = 0xFFFF,

	kDemoKeyPause = 0xFE,
	kDemoKeyEnd = 0xFF,

	kDemoStepDuration = 55	// one tick of the clock of the PC
};

struct DemoOpening {
	byte picture;
	byte duration;		// in tenths of a second
	uint16 lines[3];
};

static const DemoOpening kDemoOpenings[] = {
	{ 0, 15, { 0x8144 } }, { 20, 47, { 0x0108, 0x012B, 0x814D } }, { 21, 56, { 0x8141 } }, { 1, 32, { 0x0144, 0x8165 } },
	{ 4, 28, { 0x8037 } }, { 2, 34, { 0x8122 } }, { 8, 32, { 0x003D, 0x8062 } }, { 1, 33, { 0x013A, 0x815B } },
	{ 7, 95, { 0x0116, 0x012B, 0x8144 } }, { 9, 50, { 0x0111, 0x0130, 0x814E } }, { 11, 15, { 0x80E8 } }, { 10, 80, { 0x0104, 0x8123 } },
	{ 13, 62, { 0x0126, 0x8145 } }, { 14, 30, { 0xFFFF } }, { 15, 12, { 0xFFFF } }, { 12, 57, { 0x8112 } },
	{ 17, 40, { 0x00A1, 0x00C4, 0x80E4 } }, { 18, 53, { 0x0113, 0x812E } }, { 19, 45, { 0x8146 } }
};

// Text and voice over a picture
struct DemoMessage {
	byte duration;		// in tenths of a second, 0 after the last message
	byte text;
	uint16 lines[2];
	byte voice;
	uint16 anims;		// one bit for each animation that the message plays
};

static const DemoMessage kDemoNoMessage[] = { {} };
static const DemoMessage kDemoWalk1[] = { { 15, 1, { 0x8155 }, 0, 0 }, {} };
static const DemoMessage kDemoWalk3[] = { { 26, 8, { 0x8154 }, 7, 0 }, {} };
static const DemoMessage kDemoPicture0[] = { { 15, 0, {}, 12, 2 }, {} };
static const DemoMessage kDemoPicture1[] = { { 14, 6, { 0x8153 }, 5, kDemoAllAnims }, {} };
static const DemoMessage kDemoPicture2[] = { { 14, 7, { 0x8155 }, 6, kDemoAllAnims }, {} };
static const DemoMessage kDemoPicture3[] = { { 40, 5, { 0x8155 }, 4, kDemoAllAnims }, {} };
static const DemoMessage kDemoPicture4[] = { { 65, 12, { 0x8156 }, 14, kDemoAllAnims }, {} };
static const DemoMessage kDemoPicture5[] = { { 25, 0, {}, 9, kDemoAllAnims }, {} };
static const DemoMessage kDemoPicture6[] = { { 25, 4, { 0x8151 }, 3, kDemoAllAnims }, {} };
static const DemoMessage kDemoPicture7[] = { { 28, 2, { 0x815C }, 1, 1 }, { 34, 3, { 0x8154 }, 2, 2 }, {} };
static const DemoMessage kDemoPicture8[] = { { 15, 11, { 0x8155 }, 11, 2 }, {} };
static const DemoMessage kDemoPicture9[] = { { 14, 10, { 0x815F }, 10, kDemoAllAnims }, {} };
static const DemoMessage kDemoPicture10[] = { { 22, 0, {}, 13, 2 }, {} };
static const DemoMessage kDemoPicture12[] = { { 55, 13, { 0x8157 }, 15, kDemoAllAnims }, {} };
static const DemoMessage kDemoPicture13[] = { { 31, 9, { 0x8150 }, 8, 2 }, {} };
static const DemoMessage kDemoPicture14[] = { { 75, 14, { 0x0151, 0x816D }, 16, kDemoAllAnims }, {} };

// Walk on a map, with the recorded keys of a player
struct DemoWalk {
	byte map;
	byte tiles;
	byte characters[3];
	byte sequence;
	byte partySize;
	byte entrance;
	int shiftX;
};

static const DemoWalk kDemoWalks[] = {
	{ 0x1E, 0x06, { 0x71 }, 0x1F, 1, 0, 0 },
	{ 0x59, 0x0E, { 0x71 }, 0x7F, 1, 1, 0 },
	{ 0x5B, 0x00, { 0x6E, 0x6F }, 0x82, 2, 1, 0 },
	{ 0x4E, 0x0E, { 0x71, 0x6D }, 0x71, 3, 1, 0 },
	{ 0x1D, 0x05, { 0x71 }, 0x1E, 3, 1, -16 },
	{ 0x6C, 0x0A, { 0x71 }, 0xAA, 3, 11, 0 },
	{ 0x30, 0x03, { 0x71 }, 0x3A, 3, 2, 0 },
	{ 0x75, 0x0C, { 0x71, 0x75, 0x77 }, 0xAB, 3, 2, 12 }
};

void XentarEngine::demoRun() {
	_icpScript.setCommonByte(kCommon3dMode, 0);
	// The sequences of the maps tell if the companions are there
	_icpScript.setCommonByte(kCommonFirstCompanion, 1);
	_icpScript.setCommonByte(kCommonSecondCompanion, 1);

	while (!shouldQuit()) {
		demoTitle();
		logoShow(7000);
		palSetCurrent();
		screenClear();
		backbufClear();
		demoOpening();
		demoWelcome();
		demoStory();
		demoEnd();
	}
}

// Blink the last line until the player presses a key
void XentarEngine::demoTitle() {
	const byte kKeyEscape = 0x1B;
	const Common::Rect kBlinkRect(0, 350, 640, 400);

	palSetCurrent();
	pageSelect(kPageVram);
	picDraw(kDemoTitle, kPaletteStore);
	copyArea(kPageHidden, Common::Point(), kPageVram, Common::Rect(_screen->w, _screen->h));
	boxFillRect(kBlinkRect.left, kBlinkRect.top, kBlinkRect.width(), kBlinkRect.height(), 0);
	inputWaitRelease();
	palFadeIn();

	uint key = inputWaitTimeout(4);
	for (bool isShown = true; !key && !shouldQuit(); isShown = !isShown) {
		if (isShown)
			copyArea(kPageVram, Common::Point(kBlinkRect.left, kBlinkRect.top), kPageHidden, kBlinkRect);
		else
			boxFillRect(kBlinkRect.left, kBlinkRect.top, kBlinkRect.width(), kBlinkRect.height(), 0);
		key = inputWaitTimeout(isShown ? 8 : 4);
	}

	// The original asks for a confirmation first
	if (key == kKeyEscape)
		quitGame();
	palFadeOut();
}

void XentarEngine::demoOpening() {
	musicPlayFade(0x24, 2000);
	inputWaitRelease();
	delay(1500);
	pageSelect(kPageBack);

	for (uint i = 0; i < ARRAYSIZE(kDemoOpenings) && !shouldQuit(); ++i) {
		const DemoOpening &opening = kDemoOpenings[i];
		picDraw(kDemoFirstOpening + opening.picture);
		titleEffectA(IcpScript::getCommonPointer(kCommonViewX));

		picDraw(kDemoFirstOpeningText + i, kPaletteStore);
		demoPlayVoice(kDemoVoicesOpening, i);
		titleDrawLines(opening.lines, false);
		delay(opening.duration * 100);
		soundWait();

		if (i == ARRAYSIZE(kDemoOpenings) - 1)
			musicFadeOut(1500);
		titleDrawLines(opening.lines, true);
		backbufClear();
		titleEffectB();
		delay(600);
	}

	delay(1000);
}

// The title again, with two voices
void XentarEngine::demoWelcome() {
	palSetCurrent();
	pageSelect(kPageVram);
	picDraw(kDemoTitle, kPaletteStore);
	boxFillRect(0, 320, 640, 80, 0);
	inputWaitRelease();

	demoPlayVoice(kDemoVoicesOpening, 19);
	if (soundIsPlaying())
		inputWaitTimeout(40);
	palFadeIn();
	soundWait();

	demoPlayVoice(kDemoVoicesOpening, 20);
	inputWaitTimeout(30);
	soundWait();
	inputWaitTimeout(30);
	palFadeOut();
}

void XentarEngine::demoStory() {
	musicPlay(0x18);
	demoWalk(0, kDemoNoMessage);
	musicPlay(0x1B);
	demoWalk(1, kDemoWalk1);
	musicPlay(3);
	demoPicture(7, kDemoPicture7);
	demoPicture(6, kDemoPicture6);
	demoPicture(3, kDemoPicture3);
	musicPlay(0x0B);
	demoWalk(2, kDemoNoMessage);
	demoPicture(1, kDemoPicture1);
	demoPicture(2, kDemoPicture2);
	musicPlay(0x21);
	demoWalk(3, kDemoWalk3);
	demoPicture(13, kDemoPicture13);
	musicPlay(0x12);
	demoWalk(4, kDemoNoMessage);
	musicPlay(7);
	demoPicture(5, kDemoPicture5);
	demoPicture(9, kDemoPicture9);
	musicPlay(0x10);
	demoWalk(5, kDemoNoMessage);
	musicPlay(0x23);
	demoPicture(8, kDemoPicture8);
	musicPlay(0x30);
	demoPicture(0, kDemoPicture0);
	demoPlayAnim(0);
	demoPicture(10, kDemoPicture10);
	_anims.start(0);
	demoWait(80, 0);
	musicPlay(0x11);
	demoWalk(6, kDemoNoMessage);
	demoPicture(4, kDemoPicture4);
	musicPlay(0x27);
	demoPicture(12, kDemoPicture12);
	demoPlayAnim(2);
	delay(500);

	// The next picture replaces a part of this one
	pagePush(kPageHidden);
	gphLoadDraw(kVolPic, 15, kPaletteStore);
	pagePop();
	const Common::Rect rect = _gph.getRect();
	copyArea(kPageVram, Common::Point(rect.left, rect.top), kPageHidden, rect);
	delay(1000);
	musicFadeOut(3000);
	delay(1500);
	musicStop();
	delay(100);

	musicPlay(0x25);
	demoWalk(7, kDemoNoMessage);
	demoPicture(14, kDemoPicture14);
	musicFadeOut(3000);
	palFadeOut();
	screenClear();
}

void XentarEngine::demoEnd() {
	musicPlay(0x26);
	palSetCurrent();
	pageSelect(kPageVram);
	picDraw(kDemoFirstText, kPaletteStore);
	inputWaitRelease();
	palFadeIn();
	inputWaitTimeout(900);
	musicFadeOut(4000);
	palFadeOut();
	screenClear();
}

void XentarEngine::demoPicture(uint picture, const DemoMessage *messages) {
	palFadeOut();
	screenClear();
	_icpScript.setCommonVariable(kCommonAnimInterval, 1);
	pageSelect(kPageVram);
	gphLoadDraw(kVolPic, picture, kPaletteStore);
	palFadeIn();

	animLoad(kVolPicA2, kVolAsq2, picture);
	demoSetAnims(messages->anims, true);
	while (messages->duration && !shouldQuit())
		demoShowMessage(*messages++);
}

void XentarEngine::demoShowMessage(const DemoMessage &message) {
	if (message.text) {
		pagePush(kPageBack);
		picDraw(kDemoFirstText + message.text, kPaletteStore);
		pagePop();
	}
	demoPlayVoice(kDemoVoicesStory, message.voice);
	demoSetAnims(message.anims, true);

	if (message.text)
		titleDrawLines(message.lines, false);
	demoWait(message.duration, message.anims);
	if (message.text)
		titleDrawLines(message.lines, true);
}

// Wait for the end of the duration and of the voice. The mouths stop with the voice
void XentarEngine::demoWait(uint duration, uint16 anims) {
	const uint32 start = _system->getMillis();
	const bool hasVoice = soundIsPlaying();
	bool isStopped = false;

	while ((_system->getMillis() - start < duration * 100 || soundIsPlaying()) && !shouldQuit()) {
		gameIdle();
		if (hasVoice && !isStopped && !soundIsPlaying()) {
			demoSetAnims(anims, false);
			isStopped = true;
		}
		if (!isStopped)
			_anims.update();
	}
	_anims.finishAll();
}

void XentarEngine::demoSetAnims(uint16 anims, bool start) {
	for (uint i = 0; i < _anims.getCount(); ++i, anims >>= 1) {
		if (!(anims & 1))
			continue;
		if (start)
			_anims.start(i);
		else
			_anims.finish(i);
	}
}

void XentarEngine::demoPlayAnim(uint anim) {
	_anims.setup(anim, anim);
	_anims.playBlocking(anim);
	delay(1500);
}

void XentarEngine::demoPlayVoice(uint volume, uint entry) {
	if (!_icpScript.getCommonByte(kCommonVoicesEnabled))
		return;

	soundStop();
	const Common::String name = Common::String::format("SPK%03u", volume);
	Common::ScopedPtr<Common::SeekableReadStream> file(_volumes.loadVoice(0, name.c_str(), entry));
	if (file)
		soundPlay(*file, Audio::Mixer::kSpeechSoundType);
}

void XentarEngine::demoWalk(uint number, const DemoMessage *messages) {
	const DemoWalk &walk = kDemoWalks[number];

	_anims.free();
	if (number)
		palFadeOut();
	inputWaitRelease();
	palSetCurrent();
	pageSelect(kPageVram);
	picDraw(kDemoMapFrame, kPaletteStore);

	mapLoad(walk.map);
	pageSelect(kPageBack);
	picDraw(walk.tiles, kPaletteIgnore);
	sequenceLoad(walk.sequence);
	for (uint i = 0; i < ARRAYSIZE(walk.characters) && walk.characters[i]; ++i)
		picDraw(walk.characters[i], kPaletteIgnore);
	for (uint i = 1; i < walk.partySize; ++i)
		mapShowObject(i);
	demoDrawParty();

	_icpScript.setCommonVariable(kCommonEntranceShiftX, walk.shiftX);
	mapPlaceParty(walk.entrance);
	_icpScript.setCommonVariable(kCommonEntranceShiftX, 0);
	mapDrawTiles();

	Common::ScopedPtr<Common::SeekableReadStream> keys(_volumes.load(kVolKey, number));
	if (!keys)
		return;

	bool isFirst = true;
	byte key = keys->readByte();
	while (key != kDemoKeyEnd && !keys->eos() && !shouldQuit()) {
		delay(kDemoStepDuration);
		if (demoStep(key))
			key = keys->readByte();
		if (isFirst)
			palFadeIn();
		isFirst = false;

		if (key == kDemoKeyPause) {
			if (messages->duration)
				demoShowMessage(*messages++);
			inputWaitRelease();
			key = keys->readByte();
		}
	}

	delay(1000);
	inputWaitRelease();
}

// Draw the party after the tiles of the map, with the equipment of the demo
void XentarEngine::demoDrawParty() {
	static const struct {
		byte picture;
		int16 y;	// where to copy the picture, -1 when it is already at its place
	} kParts[] = {
		{ 0x26, -1 }, { 0x2B, 0 }, { 0x2C, 0 }, { 0x29, 0 },
		{ 0x16, -1 }, { 0x17, 32 }, { 0x18, 32 }, { 0x19, 32 },
		{ 0x7F, -1 }, { 0x80, 64 }
	};

	for (uint i = 0; i < ARRAYSIZE(kParts); ++i) {
		picDraw(kParts[i].picture, kPaletteIgnore);
		if (kParts[i].y >= 0)
			copyArea(kPageBack, Common::Point(384, kParts[i].y), kPageBack, Common::Rect(384, 320, 640, 352), true);
	}
}

// Move everything on the map, and return true when the hero has used the key
bool XentarEngine::demoStep(byte keys) {
	const uint16 hero = mapGetObject(0);
	const uint16 x = _icpScript.getWord(hero + kObjectX);
	const uint16 y = _icpScript.getWord(hero + kObjectY);
	const uint16 kNotUsed = 0x8000;

	// Only one direction at a time
	byte direction = 0;
	for (byte key = kKeyUp; key <= kKeyRight && !direction; key <<= 1)
		direction = keys & key;

	_icpScript.setCommonVariable(kCommonWalkKeys, direction | kNotUsed);
	mapUpdateObjects();
	const bool isUsed = !_icpScript.getCommonWord(kCommonWalkKeys);

	if (x != _icpScript.getWord(hero + kObjectX) || y != _icpScript.getWord(hero + kObjectY)) {
		_icpScript.setByte(hero + kObjectDirection, _icpScript.getByte(hero + kObjectDirection) ^ 1);
		demoScrollView();
	}

	mapPrepareView();
	mapDrawObjects();
	mapCopyView(kPageVram);
	return isUsed;
}

// The hero goes nearer to the sides than in the game
void XentarEngine::demoScrollView() {
	const int kMargin = 3;

	const uint16 hero = mapGetObject(0);
	const int heroX = (int16)_icpScript.getWord(hero + kObjectX);
	const int heroY = (int16)_icpScript.getWord(hero + kObjectY);
	const int x = (int16)_icpScript.getCommonWord(kCommonMapViewX);
	const int y = (int16)_icpScript.getCommonWord(kCommonMapViewY);
	const int endX = (int16)_icpScript.getCommonWord(kCommonMapViewEndX);
	const int endY = (int16)_icpScript.getCommonWord(kCommonMapViewEndY);
	int dx = 0;
	int dy = 0;

	switch ((_icpScript.getByte(hero + kObjectDirection) & 6) / 2) {
	case kDirectionUp:
		if (y > (int16)_icpScript.getCommonWord(kCommonMapTop) && heroY - y <= kMargin)
			dy = -1;
		break;
	case kDirectionDown:
		if (endY <= (int16)_icpScript.getCommonWord(kCommonMapBottom) && endY - heroY <= kMargin)
			dy = 1;
		break;
	case kDirectionLeft:
		if (x > (int16)_icpScript.getCommonWord(kCommonMapLeft) && heroX - x <= kMargin)
			dx = -1;
		break;
	default:
		if (endX <= (int16)_icpScript.getCommonWord(kCommonMapRight) && endX - heroX <= kMargin)
			dx = 1;
		break;
	}
	if (!dx && !dy)
		return;

	// The view moves by a whole tile, so the party does too
	for (uint i = 0; i < 3; ++i) {
		const uint16 state = mapGetObject(i) + kObjectState;
		_icpScript.setByte(state, _icpScript.getByte(state) & ~kStateHalfTile);
	}
	_icpScript.setCommonVariable(kCommonMapViewX, x + dx);
	_icpScript.setCommonVariable(kCommonMapViewY, y + dy);
	mapUpdateViewEnd();
	mapDrawTiles();
}

} // End of namespace Xentar
