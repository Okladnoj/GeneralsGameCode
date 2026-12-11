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

#include "GameNetwork/GenOnline/GenOnlineFileApiPath.h"

#include <windows.h>

#ifndef WC_NO_BEST_FIT_CHARS
#define WC_NO_BEST_FIT_CHARS 0x00000400
#endif

// The adapter of the Windows char file functions, which take the process code page.
namespace
{
// Fails instead of mangling characters the code page cannot represent.
bool ToProcessCodePage(const wchar_t* path, std::string& out)
{
	const bool isUtf8 = GetACP() == CP_UTF8;
	const UINT codePage = isUtf8 ? CP_UTF8 : CP_ACP;
	const DWORD flags = isUtf8 ? 0 : WC_NO_BEST_FIT_CHARS;
	BOOL usedDefaultChar = FALSE;
	BOOL* pUsedDefaultChar = isUtf8 ? nullptr : &usedDefaultChar;

	const int length = WideCharToMultiByte(codePage, flags, path, -1, nullptr, 0, nullptr, pUsedDefaultChar);
	if (length <= 0 || usedDefaultChar)
	{
		return false;
	}
	std::string narrow(length, '\0');
	const int written = WideCharToMultiByte(codePage, flags, path, -1, &narrow[0], length, nullptr, pUsedDefaultChar);
	if (written <= 0 || usedDefaultChar)
	{
		return false;
	}
	narrow.resize(written - 1);
	out = narrow;
	return true;
}
}

namespace GenOnlineFileApiPath
{
// Falls back to the ASCII 8.3 short path of an existing path when the code page cannot hold it, as on Windows versions before UTF-8 support.
bool FromWide(const std::wstring& path, std::string& out)
{
	if (ToProcessCodePage(path.c_str(), out))
	{
		return true;
	}
	wchar_t shortPath[_MAX_PATH + 1];
	const DWORD shortLength = GetShortPathNameW(path.c_str(), shortPath, _MAX_PATH + 1);
	if (shortLength == 0 || shortLength > _MAX_PATH)
	{
		return false;
	}
	return ToProcessCodePage(shortPath, out);
}
}
