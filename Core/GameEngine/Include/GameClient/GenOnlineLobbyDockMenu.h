#pragma once

#include "Common/UnicodeString.h"

class GameWindow;

// The lobby windows each dock section moves and sizes.
struct GenOnlineLobbyDockWindows
{
	GameWindow *search = nullptr;		///< games: the search field over the list
	GameWindow *filters = nullptr;		///< games: the Filters button right of the search field, optional
	GameWindow *gameList = nullptr;		///< games: the panel that holds the header cells and the list
	GameWindow *gameListBox = nullptr;
	GameWindow *players = nullptr;
	GameWindow *chat = nullptr;
	GameWindow *chatEntry = nullptr;	///< chat: the field under the list
	GameWindow *chatSend = nullptr;		///< chat: the send button right of the field
};

typedef UnicodeString (*GenOnlineLobbyDockTitleFunc)(Int section);

// Lays out the sections from the saved layout and adds the drag headers and the splitters.
void GenOnlineLobbyDockCreate(const GenOnlineLobbyDockWindows &windows, GenOnlineLobbyDockTitleFunc title);
void GenOnlineLobbyDockDestroy();
