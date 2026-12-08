// Which Claude Code plugins the window running a hook loaded.
//
// The home PCs load each app's plugin from its folder in CLAUDE_CODE_PLUGIN_DIRS
// (C:\Program Files\at-home\claude-plugins\<app>), which Claude reads once at start and passes to
// every hook it runs. While a hook moves from one app's plugin to another's (AHT-255: claude-pane
// and strip from at-home-tools' plugin to their own), the old entry is given
// --unless-plugin <new app>, so a window that loaded both runs the hook once, and a window that
// loaded only the old plugin still runs it.
#ifndef CLAUDEPLUGIN_H
#define CLAUDEPLUGIN_H

#include "base.h"

// The environment variable Claude Code reads its plugin folders from.
#define CLAUDEPLUGIN_DIRS "CLAUDE_CODE_PLUGIN_DIRS"

// The separator between folders in CLAUDEPLUGIN_DIRS: ';' on Windows, ':' elsewhere.
#ifdef _WIN32
#define CLAUDEPLUGIN_LIST_SEPARATOR ';'
#else
#define CLAUDEPLUGIN_LIST_SEPARATOR ':'
#endif

// Whether dirs (a CLAUDE_CODE_PLUGIN_DIRS value) names a plugin folder called name. A folder's
// name is its last element under either separator, compared without regard to ASCII case, as
// Windows names are; an empty name is never loaded. The list is split as a PATH-style list is:
// on Windows a ';' inside double quotes doesn't split, and the quotes are dropped.
bool claudeplugin_loaded(str dirs, str name);

// claudeplugin_loaded for the window this process runs in: its CLAUDE_CODE_PLUGIN_DIRS, unset
// being an empty list.
bool claudeplugin_loaded_here(str name);

#endif
