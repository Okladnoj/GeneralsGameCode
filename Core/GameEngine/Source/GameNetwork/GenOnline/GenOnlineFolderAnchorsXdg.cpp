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

#include "PreRTS.h"	// This must go first in EVERY cpp file in the GameEngine

#include "GameNetwork/GenOnline/GenOnlineFolderAnchors.h"

#include <cstdlib>
#include <filesystem>

// The adapter of the XDG data folder, $XDG_DATA_HOME or else ~/.local/share, which holds both folders.
namespace
{
std::wstring DataHome()
{
	const char* dataHome = getenv("XDG_DATA_HOME");
	if (dataHome != nullptr && dataHome[0] != '\0')
	{
		return std::filesystem::path(dataHome).wstring();
	}
	const char* home = getenv("HOME");
	if (home == nullptr || home[0] == '\0')
	{
		return std::wstring();
	}
	return (std::filesystem::path(home) / ".local" / "share").wstring();
}
}

namespace GenOnlineFolderAnchors
{
std::wstring SystemServiceRoot()
{
	return DataHome();
}

std::wstring SystemUserDataRoot()
{
	return DataHome();
}
}
