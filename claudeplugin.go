// Package claudeplugin says which Claude Code plugins the window running a hook loaded.
//
// The home PCs load each app's plugin from its folder in CLAUDE_CODE_PLUGIN_DIRS
// (C:\Program Files\at-home\claude-plugins\<app>), which Claude reads once at start and
// passes to every hook it runs. While a hook moves from one app's plugin to another's
// (AHT-255: claude-pane and tmux-strip from at-home-tools' plugin to agent-tools'), the
// old entry is given --unless-plugin <new app>, so a window that loaded both runs the
// hook once, and a window that loaded only the old plugin still runs it.
package claudeplugin

import (
	"os"
	"path/filepath"
	"strings"
)

// Dirs is the environment variable Claude Code reads its plugin folders from.
const Dirs = "CLAUDE_CODE_PLUGIN_DIRS"

// Loaded reports whether dirs (a CLAUDE_CODE_PLUGIN_DIRS value) names a plugin folder
// called name. A folder's name is its last element, compared without regard to case,
// as Windows names are; an empty name is never loaded.
func Loaded(dirs, name string) bool {
	if name == "" {
		return false
	}
	for _, dir := range filepath.SplitList(dirs) {
		dir = strings.TrimRight(strings.TrimSpace(dir), `/\`)
		if dir == "" {
			continue
		}
		if strings.EqualFold(lastElement(dir), name) {
			return true
		}
	}
	return false
}

// LoadedHere is Loaded for the window this process runs in.
func LoadedHere(name string) bool { return Loaded(os.Getenv(Dirs), name) }

// lastElement is a folder's last path element under either separator, so a Windows
// list reads the same when the tests run elsewhere.
func lastElement(dir string) string {
	if i := strings.LastIndexAny(dir, `/\`); i >= 0 {
		return dir[i+1:]
	}
	return dir
}
