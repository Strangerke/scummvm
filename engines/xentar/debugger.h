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

#ifndef XENTAR_DEBUGGER_H
#define XENTAR_DEBUGGER_H

#include "gui/debugger.h"

namespace Xentar {

class XentarEngine;

/** Console of ScummVM, with commands to test the game */
class Debugger : public GUI::Debugger {
public:
	Debugger(XentarEngine *engine);

private:
	bool cmdRecover(int argc, const char **argv);
	bool cmdLevelUp(int argc, const char **argv);

	XentarEngine *_engine;
};

} // End of namespace Xentar

#endif
