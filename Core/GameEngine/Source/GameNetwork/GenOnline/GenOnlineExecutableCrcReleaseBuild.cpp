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

#include "GameNetwork/GenOnline/GenOnlineExecutableCrc.h"

#include "Common/GlobalData.h"
#include "GameNetwork/GenOnline/GenOnlineDefines.h"
#include "GameNetwork/GenOnline/GenOnlineInclude.h"
#include "GameNetwork/GenOnline/GenOnlineInit.h"
#include "GameNetwork/GenOnline/GenOnlineRealtimeBridge.h"
#include "GameNetwork/GenOnline/HTTP/HTTPManager.h"
#include "GameNetwork/GenOnline/Realtime/RealtimeRest.h"
#include "GenOnlineExecutableCrcConfig.h"

#include <cstdlib>
#include <map>
#include <optional>
#include <string>

// The adapter of a platform whose program is not the Windows release program. It presents the CRC of the release
// program that the service names. Until the service names one, it presents the CRC from the build configuration.
namespace
{
// The first answer after a release waits for the service to download that release.
constexpr int kReleaseBuildTimeoutMs = 15000;

std::optional<UnsignedInt> s_serviceCrc;

const char* ConfiguredCrcText()
{
#if RTS_GENERALS
	return GENONLINE_RELEASE_EXECUTABLE_CRC_GENERALS;
#else
	return GENONLINE_RELEASE_EXECUTABLE_CRC_ZEROHOUR;
#endif
}

std::optional<UnsignedInt> ConfiguredCrc()
{
	const char* text = ConfiguredCrcText();
	if (text[0] == '\0')
	{
		return std::nullopt;
	}

	return static_cast<UnsignedInt>(std::strtoul(text, nullptr, 10));
}

void ApplyReleaseBuildAnswer(const GenOnlineRealtime::RestOutcome& outcome)
{
	GenOnlineRealtime::ReleaseBuildResponse answer;
	if (!outcome.Data(answer))
	{
		NetworkLog(ELogVerbosity::LOG_RELEASE, "[ReleaseBuild] The service named no release build (status %d, error '%s'), the exe CRC stays %u",
			outcome.status, outcome.error.code.c_str(), TheGlobalData->m_exeCRC);
		return;
	}

	s_serviceCrc = answer.crc;
	TheWritableGlobalData->refreshExeCRC();
	NetworkLog(ELogVerbosity::LOG_RELEASE, "[ReleaseBuild] %s of %lld bytes has CRC %u and SHA-256 %s, the exe CRC is now %u",
		answer.file_name.c_str(), static_cast<long long>(answer.size), answer.crc, answer.sha256.c_str(), TheGlobalData->m_exeCRC);
}

void SendReleaseBuildRequest(GenOnlineRealtimeBridge::HTTPDoneCallback fnAnswer)
{
	GenOnlineServicesManager* manager = GenOnlineServicesManager::GetInstance();
	if (manager == nullptr || manager->GetHTTPManager() == nullptr)
	{
		fnAnswer(false, 0, std::string(), nullptr);
		return;
	}

	const std::string strURI = GenOnlineServicesManager::GetAPIEndpoint("") + GenOnlineRealtime::RestReleaseBuildPath(GENONLINE_CLIENT_ID);
	std::map<std::string, std::string> mapHeaders;
	manager->GetHTTPManager()->SendGETRequest(strURI.c_str(), EIPProtocolVersion::DONT_CARE, mapHeaders, fnAnswer, nullptr, kReleaseBuildTimeoutMs);
}
} // namespace

namespace GenOnlineExecutableCrc
{
void FetchReleaseProgramCrc(std::function<void()> fnDone)
{
	GenOnlineServicesManager* owner = GenOnlineServicesManager::GetInstance();
	GenOnlineRealtimeBridge::SendWithStandbyRetry("GET /api/v1/release_build",
		SendReleaseBuildRequest,
		[fnDone](bool bSuccess, int statusCode, std::string strBody, HTTPRequest*)
		{
			ApplyReleaseBuildAnswer(GenOnlineRealtime::MakeRestOutcome(bSuccess, statusCode, strBody));
			fnDone();
		},
		[owner]()
		{
			return GenOnlineServicesManager::GetInstance() == owner;
		});
}

bool GetReleaseProgramCrc(UnsignedInt& crc)
{
	if (s_serviceCrc.has_value())
	{
		crc = *s_serviceCrc;
		return true;
	}

	const std::optional<UnsignedInt> configured = ConfiguredCrc();
	if (!configured.has_value())
	{
		return false;
	}

	crc = *configured;
	return true;
}
}
