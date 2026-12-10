#include <gtest/gtest.h>

#include "GameNetwork/GenOnline/GenOnlineLobbyFilter.h"

static GenOnlineLobbyFilterFacts OpenGame()
{
	GenOnlineLobbyFilterFacts facts;
	facts.currentPlayers = 2;
	facts.maxPlayers = 4;
	facts.game = "zerohour";
	facts.latency = 120;
	return facts;
}

TEST(GenOnlineLobbyFilter, NoToggleListsEveryGameOfTheLocalGame)
{
	GenOnlineLobbyFilterFacts full = OpenGame();
	full.currentPlayers = 4;
	full.passworded = true;
	full.latency = 900;
	EXPECT_TRUE(GenOnlineLobbyPassesFilter(GenOnlineLobbyFilter(), full, "zerohour"));
	EXPECT_EQ(GenOnlineLobbyFilter().ActiveCount(), 0);
}

TEST(GenOnlineLobbyFilter, EachToggleHidesItsGames)
{
	GenOnlineLobbyFilter filter;
	filter.openSlots = true;
	GenOnlineLobbyFilterFacts full = OpenGame();
	full.currentPlayers = 4;
	EXPECT_FALSE(GenOnlineLobbyPassesFilter(filter, full, "zerohour"));
	EXPECT_TRUE(GenOnlineLobbyPassesFilter(filter, OpenGame(), "zerohour"));

	filter = GenOnlineLobbyFilter();
	filter.hidePassworded = true;
	GenOnlineLobbyFilterFacts locked = OpenGame();
	locked.passworded = true;
	EXPECT_FALSE(GenOnlineLobbyPassesFilter(filter, locked, "zerohour"));

	filter = GenOnlineLobbyFilter();
	filter.anticheatOnly = true;
	GenOnlineLobbyFilterFacts eac = OpenGame();
	eac.easyAnticheat = true;
	EXPECT_FALSE(GenOnlineLobbyPassesFilter(filter, OpenGame(), "zerohour"));
	EXPECT_TRUE(GenOnlineLobbyPassesFilter(filter, eac, "zerohour"));

	filter = GenOnlineLobbyFilter();
	filter.rankedOnly = true;
	GenOnlineLobbyFilterFacts ranked = OpenGame();
	ranked.ranked = true;
	EXPECT_FALSE(GenOnlineLobbyPassesFilter(filter, OpenGame(), "zerohour"));
	EXPECT_TRUE(GenOnlineLobbyPassesFilter(filter, ranked, "zerohour"));

	filter = GenOnlineLobbyFilter();
	filter.sameGame = true;
	EXPECT_FALSE(GenOnlineLobbyPassesFilter(filter, OpenGame(), "generals"));
	EXPECT_TRUE(GenOnlineLobbyPassesFilter(filter, OpenGame(), "zerohour"));

	filter = GenOnlineLobbyFilter();
	filter.maxLatency = 100;
	EXPECT_FALSE(GenOnlineLobbyPassesFilter(filter, OpenGame(), "zerohour"));
	filter.maxLatency = 150;
	EXPECT_TRUE(GenOnlineLobbyPassesFilter(filter, OpenGame(), "zerohour"));
	EXPECT_EQ(filter.ActiveCount(), 1);
}

TEST(GenOnlineLobbyFilter, UnknownGameAndConnectionNeverHideAGame)
{
	GenOnlineLobbyFilter filter;
	filter.sameGame = true;
	filter.maxLatency = 100;
	GenOnlineLobbyFilterFacts unknown = OpenGame();
	unknown.game.clear();
	unknown.latency = 0;
	EXPECT_TRUE(GenOnlineLobbyPassesFilter(filter, unknown, "zerohour"));
	unknown.latency = -1;
	EXPECT_TRUE(GenOnlineLobbyPassesFilter(filter, unknown, "zerohour"));
}

TEST(GenOnlineLobbyFilter, TheSettingsKeepEveryToggle)
{
	GenOnlineLobbyFilter filter;
	filter.openSlots = true;
	filter.rankedOnly = true;
	filter.maxLatency = 250;
	EXPECT_EQ(GenOnlineLobbyFilter::FromJson(filter.ToJson()), filter);
	EXPECT_EQ(filter.ActiveCount(), 3);
}

TEST(GenOnlineLobbyFilter, TheDefaultShowsOnlyGamesOfTheLocalGame)
{
	GenOnlineLobbyFilter filter;
	EXPECT_EQ(filter.ActiveCount(), 0);
	EXPECT_FALSE(GenOnlineLobbyPassesFilter(filter, OpenGame(), "generals"));
	EXPECT_TRUE(GenOnlineLobbyPassesFilter(filter, OpenGame(), "zerohour"));

	filter.sameGame = false;
	EXPECT_EQ(filter.ActiveCount(), 1);
	EXPECT_TRUE(GenOnlineLobbyPassesFilter(filter, OpenGame(), "generals"));
	EXPECT_EQ(GenOnlineLobbyFilter::FromJson(filter.ToJson()), filter);
}

TEST(GenOnlineLobbyFilter, AnUnreadableValueKeepsItsDefault)
{
	const nlohmann::json json = { {"open_slots", "yes"}, {"hide_passworded", true}, {"max_latency", -40} };
	const GenOnlineLobbyFilter filter = GenOnlineLobbyFilter::FromJson(json);
	EXPECT_FALSE(filter.openSlots);
	EXPECT_TRUE(filter.hidePassworded);
	EXPECT_EQ(filter.maxLatency, 0);
	EXPECT_EQ(GenOnlineLobbyFilter::FromJson(nlohmann::json::array()), GenOnlineLobbyFilter());
}
