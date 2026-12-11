#pragma once

class GameWindow;

// GenOnline @feature arcticdolphin 11/12/2026 The LAN lobby takes the dock, the game cards and the clear button of the online lobby.
void GenOnlineLanLobbyInit(GameWindow *nameEntry, GameWindow *games, GameWindow *players, GameWindow *chat, GameWindow *chatEntry,
	GameWindow *chatSend);
void GenOnlineLanLobbyShutdown();
