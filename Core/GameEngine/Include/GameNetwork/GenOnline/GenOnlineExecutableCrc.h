/*
**	Command & Conquer Generals Zero Hour(tm)
**	Copyright 2026 TheSuperHackers
**
**	This program is free software: you can redistribute it and/or modify
**	it under the terms of the GNU General Public License as published by
**	the Free Software Foundation, either version 3 of the License, or
**	(at your option) any later version.
**
**	This program is distributed in the hope that it will be useful,
**	but WITHOUT ANY WARRANTY; without even the implied warranty of
**	MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
**	GNU General Public License for more details.
**
**	You should have received a copy of the GNU General Public License
**	along with this program.  If not, see <http://www.gnu.org/licenses/>.
*/

///////////////////////////////////////////////////////////////////////////////

#pragma once

#include <functional>

// The executable part of the exe CRC that lobbies and replays compare. A build whose program is not the
// Windows release program presents the CRC of that program, so its players meet the players of the release.
// The platform profile chooses the adapter. The Null adapter leaves the game to read its own program.
namespace GenOnlineExecutableCrc
{
// Asks the service for the CRC of the release program and calls fnDone once the answer is in. An answer
// refreshes the exe CRC of the game.
void FetchReleaseProgramCrc(std::function<void()> fnDone);

// The CRC of the release program that this build presents. False leaves the game to read its own program.
bool GetReleaseProgramCrc(UnsignedInt& crc);
}
