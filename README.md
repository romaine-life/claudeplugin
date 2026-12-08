# claudeplugin

> A library of [ix](https://forgejo.romaine.life/ix/ix), the world: ix is its first consumer,
> and what ix needs decides a change here.

Says which Claude Code plugins the window running a hook loaded.

The home PCs load each app's plugin from its folder in `CLAUDE_CODE_PLUGIN_DIRS`
(`C:\Program Files\at-home\claude-plugins\<app>`), which Claude reads once at start and passes
to every hook it runs. While a hook moves from one app's plugin to another's (AHT-255:
claude-pane and strip from at-home-tools' plugin to their own), the old entry is given
`--unless-plugin <new app>`, so a window that loaded both runs the hook once, and a window that
loaded only the old plugin still runs it.

A component of the ix world, in C ([ORD-169](https://openproject.home.romaine.life/wp/ORD-169),
ORD-129). The Rust it was ported from is in this repository's history up to `1365fdc`, and the Go
package before it at v0.1.2. It was agent-tools' `claudeplugin` package until shared packages got
repositories of their own ([AGT-85](https://openproject.home.romaine.life/wp/AGT-85),
[AHT-258](https://openproject.home.romaine.life/wp/AHT-258)).

## Using it

```c
#include "claudeplugin.h"

// dirs: the hook's CLAUDE_CODE_PLUGIN_DIRS, handed in by its caller.
if (claudeplugin_loaded(dirs, STR("agent-tools"))) { ... }
```

| Call | Says |
| --- | --- |
| `claudeplugin_loaded(str dirs, str name)` | Whether the plugin folder list `dirs` holds app `name`'s plugin |
| `CLAUDEPLUGIN_DIRS` | `CLAUDE_CODE_PLUGIN_DIRS` |
| `CLAUDEPLUGIN_LIST_SEPARATOR` | `;` on Windows, `:` elsewhere |

A folder's name is its last element under either separator, trimmed of space and trailing
separators, compared without regard to case; an empty name is never loaded. The list splits as a
PATH-style list does: on Windows a `;` inside double quotes doesn't split, and the quotes are
dropped.

- **Its prefix is `claudeplugin_`** (`CLAUDEPLUGIN_` for macros), in the `prefix` file the house
  checker reads.
- **It uses ix/base** (the `uses` file): `str` and `struct buf`. `claudeplugin_loaded` allocates
  only for an entry holding quotes, and gives it back before it returns.
- **It reads no environment and calls no OS.** The Rust's `loaded_here` read
  `CLAUDE_CODE_PLUGIN_DIRS` itself; in the world only ix/platform reads the environment, for its
  fixed list, and the value is handed in (kb c-world-strangers-enforced), so the caller passes it to
  `claudeplugin_loaded`.

Where it differs from the Rust: space is ASCII's (space, tab, newline, vertical tab, form feed,
carriage return), and case is folded for ASCII letters only. The Rust took both from gostrings, the
port of Go's strings package, which isn't ported (ORD-112). Plugin folders are app names, which
are ASCII.

## Testing

With Ammon and its pinned toolchain (romaine-life/ammon), beside a checkout of ix/base:

    ammon . --name claudeplugin --with base=<ix/base checkout>

`test/claudeplugin_test.c` is the Rust's test (the Go's TestLoaded) on Ammon's test harness, with
two cases of quoted entries on Windows and one elsewhere, where a quote is part of the name.

## How it ships

As a component of the world: every pull request runs the C suite (pipeline-templates
`suites/c`, topic `ci-c`): the build and tests under ASan and UBSan on Windows and Linux,
LeakSanitizer and ThreadSanitizer on Linux, clang-tidy and the house checker. It ships inside
ix.exe once the world is born (kb c-world-birth-playbook), not as a release of its own.
