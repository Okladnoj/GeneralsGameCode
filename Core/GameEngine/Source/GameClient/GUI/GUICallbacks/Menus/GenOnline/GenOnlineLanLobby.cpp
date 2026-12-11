#include "PreRTS.h"	// This must go first in EVERY cpp file in the GameEngine

#include "GameClient/GenOnlineLanLobby.h"

#include "GameClient/GadgetListBox.h"
#include "GameClient/GameText.h"
#include "GameClient/GameWindow.h"
#include "GameClient/GameWindowManager.h"
#include "Common/NameKeyGenerator.h"
#include "GameClient/GenOnlineLobbyDockMenu.h"
#include "GameClient/GenOnlineMiniProfile.h"
#include "GameClient/GenOnlineTextEntryEdit.h"
#include "GameClient/MapUtil.h"
#include "GameClient/Mouse.h"
#include "GameNetwork/LANAPICallbacks.h"
#include "GameNetwork/LANGameInfo.h"

namespace
{
// The hover card of a LAN game: its map, settings and the players and AI in its slots.
void gameTooltip(GameWindow *window, WinInstanceData *, UnsignedInt mouse)
{
	Int row = -1, column = -1;
	GadgetListBoxGetEntryBasedOnXY(window, LOLONGTOSHORT(mouse), HILONGTOSHORT(mouse), row, column);
	LANGameInfo *game = (row >= 0 && TheLAN != nullptr) ? TheLAN->LookupGameByListOffset(row) : nullptr;
	if (game == nullptr)
	{
		return;
	}

	std::vector<GenOnlineProfileLine> lines;
	auto add = [&lines](const UnicodeString &label, const UnicodeString &value, Bool bright = FALSE, Bool section = FALSE)
	{
		GenOnlineProfileLine line;
		line.label = label;
		line.value = value;
		line.bright = bright;
		line.section = section;
		lines.push_back(line);
	};

	UnicodeString value;
	add(UnicodeString(L"SETTINGS"), UnicodeString::TheEmptyString, FALSE, TRUE);
	value.format(L"$%u", (unsigned)game->getStartingCash().countMoney());
	add(UnicodeString(L"Starting cash"), value);
	add(UnicodeString(L"Superweapons"), UnicodeString(game->getSuperweaponRestriction() ? L"Limited" : L"Unlimited"));

	Int players = 0;
	UnicodeString host;
	std::vector<UnicodeString> names;
	for (Int i = 0; i < MAX_SLOTS; ++i)
	{
		const GameSlot *slot = game->getConstSlot(i);
		if (slot == nullptr)
		{
			continue;
		}
		if (slot->isHuman())
		{
			names.push_back(slot->getName());
			if (host.isEmpty())
			{
				host = slot->getName();
			}
			++players;
		}
		else if (slot->isAI())
		{
			const SlotState state = slot->getState();
			names.push_back(TheGameText->fetch(state == SLOT_EASY_AI ? "GUI:EasyAI" : state == SLOT_MED_AI ? "GUI:MediumAI" : "GUI:HardAI"));
			++players;
		}
	}
	value.format(L"PLAYERS  %d", players);
	add(value, UnicodeString::TheEmptyString, FALSE, TRUE);
	for (const UnicodeString &name : names)
	{
		add(name, UnicodeString::TheEmptyString, TRUE);
	}

	UnicodeString subtitle;
	const MapMetaData *map = TheMapCache != nullptr ? TheMapCache->findMap(game->getMap()) : nullptr;
	if (map != nullptr)
	{
		subtitle = map->m_displayName;
	}
	else
	{
		subtitle.translate(game->getMap().reverseFind('\\') ? game->getMap().reverseFind('\\') + 1 : game->getMap().str());
	}
	UnicodeString detail;
	detail.format(L"Hosted by %ls", host.str());

	Int left, top, width, height;
	window->winGetScreenPosition(&left, &top);
	window->winGetSize(&width, &height);
	TheMouse->setCursorTooltip(UnicodeString::TheEmptyString);
	GenOnlineShowGameCard((int64_t)game->getIP(0), game->getName(), subtitle, detail,
		map != nullptr ? getMapPreviewImage(map->m_fileName) : nullptr, lines, left, top, left + width, top + height);
}
}

void GenOnlineLanLobbyInit(GameWindow *nameEntry, GameWindow *games, GameWindow *players, GameWindow *chat, GameWindow *chatEntry,
	GameWindow *chatSend)
{
	if (nameEntry != nullptr)
	{
		GenOnlineTextEntrySetClearButton(nameEntry, TRUE);
	}
	// the clear button lives in the name field, the cards replace Game Info and the dock handles replace the headings
	for (const char *name : { "LanLobbyMenu.wnd:ButtonClear", "LanLobbyMenu.wnd:StaticTextGameInfo", "LanLobbyMenu.wnd:StaticTextGameInfoHeading",
		"LanLobbyMenu.wnd:StaticTextGames", "LanLobbyMenu.wnd:StaticTextPlayers" })
	{
		if (GameWindow *window = TheWindowManager->winGetWindowFromId(nullptr, TheNameKeyGenerator->nameToKey(name)))
		{
			window->winHide(TRUE);
		}
	}
	if (games != nullptr)
	{
		games->winSetTooltipFunc(gameTooltip);
	}
	GenOnlineLobbyDockWindows dock;
	dock.gameList = games;
	dock.gameListBox = games;
	dock.players = players;
	dock.chat = chat;
	dock.chatEntry = chatEntry;
	dock.chatSend = chatSend;
	GenOnlineLobbyDockCreate(dock);
}

void GenOnlineLanLobbyShutdown()
{
	GenOnlineLobbyDockDestroy();
}
