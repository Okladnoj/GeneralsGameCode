# The browser loads no plugins, has no C runtime failure handlers and no crash daemon, so those ports use their Null adapter.
# The page sets HOME to its storage, and the game keeps its folders there in the XDG layout.
genonline_platform_use(GenOnlineFolderAnchors Xdg)
genonline_platform_use(GenOnlineFileApiPath Utf8)
