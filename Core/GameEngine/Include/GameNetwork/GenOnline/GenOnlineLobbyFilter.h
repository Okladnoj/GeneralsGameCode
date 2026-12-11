#pragma once

#include <algorithm>
#include <string>

#include "GameNetwork/GenOnline/json.hpp"

// The toggles of the Filters menu over the custom game list, saved as lobby.filters in settings.client.json.
struct GenOnlineLobbyFilter
{
	bool openSlots = false;
	bool hidePassworded = false;
	bool anticheatOnly = false;
	bool rankedOnly = false;
	// Each game lists only its own games by default, because a join from the other game is refused.
	bool sameGame = true;

	int ActiveCount() const
	{
		const GenOnlineLobbyFilter defaults;
		return (openSlots != defaults.openSlots ? 1 : 0) + (hidePassworded != defaults.hidePassworded ? 1 : 0)
			+ (anticheatOnly != defaults.anticheatOnly ? 1 : 0) + (rankedOnly != defaults.rankedOnly ? 1 : 0)
			+ (sameGame != defaults.sameGame ? 1 : 0);
	}

	bool operator==(const GenOnlineLobbyFilter &other) const
	{
		return openSlots == other.openSlots && hidePassworded == other.hidePassworded && anticheatOnly == other.anticheatOnly
			&& rankedOnly == other.rankedOnly && sameGame == other.sameGame;
	}
	bool operator!=(const GenOnlineLobbyFilter &other) const { return !(*this == other); }

	nlohmann::json ToJson() const
	{
		return { {"open_slots", openSlots}, {"hide_passworded", hidePassworded}, {"anticheat_only", anticheatOnly},
			{"ranked_only", rankedOnly}, {"same_game", sameGame} };
	}

	// Keys that are missing or of the wrong type keep their default, so an older or edited file never fails to load.
	static GenOnlineLobbyFilter FromJson(const nlohmann::json &json)
	{
		GenOnlineLobbyFilter filter;
		if (!json.is_object())
		{
			return filter;
		}
		const auto flag = [&json](const char *key, bool &value)
		{
			if (json.contains(key) && json[key].is_boolean())
			{
				value = json[key].get<bool>();
			}
		};
		flag("open_slots", filter.openSlots);
		flag("hide_passworded", filter.hidePassworded);
		flag("anticheat_only", filter.anticheatOnly);
		flag("ranked_only", filter.rankedOnly);
		flag("same_game", filter.sameGame);
		return filter;
	}
};

// What the filter checks of one listed game.
struct GenOnlineLobbyFilterFacts
{
	int currentPlayers = 0;
	int maxPlayers = 0;
	bool passworded = false;
	bool easyAnticheat = false;
	bool ranked = false;
	// The game of the host client, empty from an older service.
	std::string game;
};

// A game with an unknown host game passes the same game toggle, so missing data never hides a game.
inline bool GenOnlineLobbyPassesFilter(const GenOnlineLobbyFilter &filter, const GenOnlineLobbyFilterFacts &facts, const std::string &localGame)
{
	if (filter.openSlots && facts.currentPlayers >= facts.maxPlayers)
	{
		return false;
	}
	if (filter.hidePassworded && facts.passworded)
	{
		return false;
	}
	if (filter.anticheatOnly && !facts.easyAnticheat)
	{
		return false;
	}
	if (filter.rankedOnly && !facts.ranked)
	{
		return false;
	}
	if (filter.sameGame && !facts.game.empty() && facts.game != localGame)
	{
		return false;
	}
	return true;
}
