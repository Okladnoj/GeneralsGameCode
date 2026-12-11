#include <gtest/gtest.h>

#include "GameNetwork/GenOnline/GenOnlineClientFile.h"

TEST(GenOnlineClientFileDataFolder, ReadsTheFolderAnchorsAsTheLauncherWroteThem)
{
	const nlohmann::json settings = nlohmann::json::parse(R"({
		"data": {"service_folder": "C:\\Users\\p\\AppData\\Local\\genonline", "user_data_folder": "/Users/p/Library/Application Support"}
	})");

	EXPECT_EQ(GenOnlineClientFile::DataFolder(settings, GenOnlineClientFile::ServiceFolderKey), "C:\\Users\\p\\AppData\\Local\\genonline");
	EXPECT_EQ(GenOnlineClientFile::DataFolder(settings, GenOnlineClientFile::UserDataFolderKey), "/Users/p/Library/Application Support");
}

TEST(GenOnlineClientFileDataFolder, MissingOrWrongTypesGiveNoFolder)
{
	EXPECT_EQ(GenOnlineClientFile::DataFolder(nlohmann::json::object(), "service_folder"), "");
	EXPECT_EQ(GenOnlineClientFile::DataFolder(nlohmann::json::parse(R"({"data": []})"), "service_folder"), "");
	EXPECT_EQ(GenOnlineClientFile::DataFolder(nlohmann::json::parse(R"({"data": {"service_folder": 5}})"), "service_folder"), "");
	EXPECT_EQ(GenOnlineClientFile::DataFolder(nlohmann::json::parse(R"({"data": {"user_data_folder": "C:/A"}})"), "service_folder"), "");
	EXPECT_EQ(GenOnlineClientFile::DataFolder(nlohmann::json::parse(R"({"data": {}})"), nullptr), "");
}

TEST(GenOnlineClientFileDataFolder, AnOverlayReplacesTheFileFolder)
{
	const nlohmann::json file = nlohmann::json::parse(R"({"data": {"user_data_folder": "C:/A", "game_folders": {"zerohour": "C:/B"}}})");
	const nlohmann::json overlay = nlohmann::json::parse(R"({"data": {"user_data_folder": "D:/C"}})");
	const nlohmann::json merged = GenOnlineClientFile::MergeOverlay(file, overlay);

	EXPECT_EQ(GenOnlineClientFile::DataFolder(merged, GenOnlineClientFile::UserDataFolderKey), "D:/C");
	EXPECT_EQ(GenOnlineClientFile::GameFolder(merged, "zerohour"), "C:/B");
}
