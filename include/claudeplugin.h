// The Claude Code plugin of a session ix runs: the world's hooks and MCP servers, each a request to
// ix's own port (kb outside-calls-ix-over-the-network, claude-acts-through-ix), so nothing Claude
// does starts a process of ix.exe.
//
// Only a session ix starts is given it: whoever starts Claude writes the folder (claudeplugin_write),
// names it (--plugin-dir) and gives Claude CLAUDEPLUGIN_SESSION. It is never among the folders of CLAUDE_CODE_PLUGIN_DIRS, which every
// Claude session on the PC loads: ix's tools aren't wired into a session outside it (kb
// should-ix-tool-guard-run-session-outside).
//
// Claude Code's SessionStart takes no HTTP hook, so the plugin has none: what a session needs as it
// starts is its starter's, or is done at its first prompt.
#ifndef CLAUDEPLUGIN_H
#define CLAUDEPLUGIN_H

#include "base.h"

// ix's port on this PC's loopback, as the plugin's files spell it (anvil/roles' ROLES_HOUSE_PORT).
#define CLAUDEPLUGIN_PORT 9422
// The header each of the plugin's requests names its session by: the one its pane is marked with
// (@claude-harness-session), which whoever starts Claude gives it in this variable. The session's id
// in a hook's JSON isn't that: /clear moves Claude to another.
#define CLAUDEPLUGIN_HEADER "X-Ix-Claude"
#define CLAUDEPLUGIN_SESSION "CLAUDE_HARNESS_SESSION"

// One file of the plugin, its path from the plugin's folder with '/' between names.
struct claudeplugin_file {
    const char *path;
    str bytes;
};
const struct claudeplugin_file *claudeplugin_files(size_t *count);

// Makes folder the plugin's, each file written only where its bytes differ. Safe beside another
// session's start: a file is replaced whole.
STATUS enum status claudeplugin_write(str folder, struct error *err);

// ---- what the port answers for it

enum : size_t { CLAUDEPLUGIN_WORDS = 2 };

// A hook the plugin names: a POST of the event's JSON to path.
struct claudeplugin_hook {
    const char *path;                      // "/claude/hook/strip/note"
    const char *app;                       // the world's app that answers it
    const char *words[CLAUDEPLUGIN_WORDS]; // the app's words, the event's JSON its standard input
    size_t word_count;
    // The port answers 202 at once and the app runs after: Claude doesn't wait for it, as an HTTP
    // hook can't be async, and a SessionEnd hook has 1.5 s.
    bool answer_first;
};
const struct claudeplugin_hook *claudeplugin_hooks(size_t *count);
// The hook at path, or nullptr: nothing else can be asked for by this route.
const struct claudeplugin_hook *claudeplugin_hook_at(str path);

#endif
