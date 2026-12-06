//! Which Claude Code plugins the window running a hook loaded: the Go package
//! `forgejo.romaine.life/ordos/claudeplugin` in Rust (ATT-145).
//!
//! The home PCs load each app's plugin from its folder in `CLAUDE_CODE_PLUGIN_DIRS`
//! (`C:\Program Files\at-home\claude-plugins\<app>`), which Claude reads once at start and
//! passes to every hook it runs. While a hook moves from one app's plugin to another's
//! (AHT-255: claude-pane and tmux-strip from at-home-tools' plugin to agent-tools'), the
//! old entry is given `--unless-plugin <new app>`, so a window that loaded both runs the
//! hook once, and a window that loaded only the old plugin still runs it.

use gostrings::strings::{equal_fold, trim_right, trim_space};

/// The environment variable Claude Code reads its plugin folders from.
pub const DIRS: &str = "CLAUDE_CODE_PLUGIN_DIRS";

/// Whether `dirs` (a `CLAUDE_CODE_PLUGIN_DIRS` value) names a plugin folder called `name`.
/// A folder's name is its last element, compared without regard to case, as Windows names
/// are; an empty name is never loaded.
pub fn loaded(dirs: &str, name: &str) -> bool {
    if name.is_empty() {
        return false;
    }
    gopath::split_list(dirs).iter().any(|dir| {
        let dir = trim_right(trim_space(dir), r"/\");
        !dir.is_empty() && equal_fold(last_element(dir), name)
    })
}

/// [`loaded`] for the window this process runs in.
pub fn loaded_here(name: &str) -> bool {
    let dirs = std::env::var_os(DIRS).unwrap_or_default();
    loaded(&dirs.to_string_lossy(), name)
}

/// A folder's last path element under either separator, so a Windows list reads the same
/// when the tests run elsewhere.
fn last_element(dir: &str) -> &str {
    match dir.rfind(['/', '\\']) {
        Some(i) => &dir[i + 1..],
        None => dir,
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    /// The Go's TestLoaded.
    #[test]
    fn loaded_names_the_last_element() {
        let sep = gopath::LIST_SEPARATOR;
        let home = format!(
            r"C:\Program Files\at-home\claude-plugins\at-claude{sep}C:\Program Files\at-home\claude-plugins\at-home-tools"
        );
        let cases = [
            (home.clone(), "at-home-tools", true),
            (home.clone(), "agent-tools", false),
            (
                format!(r"{home}{sep}C:\Program Files\at-home\claude-plugins\agent-tools\"),
                "agent-tools",
                true,
            ),
            (
                format!("{home}{sep}C:/Program Files/at-home/claude-plugins/Agent-Tools"),
                "agent-tools",
                true,
            ),
            (r"C:\x\not-agent-tools".to_string(), "agent-tools", false),
            (String::new(), "agent-tools", false),
            (home.clone(), "", false),
            (format!("{sep} {sep}"), "agent-tools", false),
        ];
        for (dirs, name, want) in cases {
            assert_eq!(loaded(&dirs, name), want, "loaded({dirs:?}, {name:?})");
        }
    }
}
