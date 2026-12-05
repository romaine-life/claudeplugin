# claudeplugin

> A library of [ordos](https://forgejo.romaine.life/ordos/ordos): ordos is its first consumer,
> and what ordos needs decides a change here. Repositories outside ordos use it too, from
> `forgejo.romaine.life/ordos/claudeplugin`; what they need comes second.

Says which Claude Code plugins the window running a hook loaded.

The home PCs load each app's plugin from its folder in `CLAUDE_CODE_PLUGIN_DIRS`
(`C:\Program Files\at-home\claude-plugins\<app>`), which Claude reads once at start and passes
to every hook it runs. While a hook moves from one app's plugin to another's (AHT-255:
claude-pane and tmux-strip from at-home-tools' plugin to their own), the old entry is given
`--unless-plugin <new app>`, so a window that loaded both runs the hook once, and a window that
loaded only the old plugin still runs it.

- `Loaded(dirs, name)`: whether the plugin folder list `dirs` holds app `name`'s plugin.
- `LoadedHere(name)`: the same for this process's `CLAUDE_CODE_PLUGIN_DIRS`.

It was agent-tools' `claudeplugin` package until shared packages got repositories of their own
([AGT-85](https://openproject.home.romaine.life/wp/AGT-85),
[AHT-258](https://openproject.home.romaine.life/wp/AHT-258)).

## Using it

```text
require forgejo.romaine.life/ordos/claudeplugin v0.1.0
```

```go
import "forgejo.romaine.life/ordos/claudeplugin"

if unless != "" && claudeplugin.LoadedHere(unless) {
    return // the new plugin runs this hook
}
```

## Rust

The same in Rust: the crate `claudeplugin` in `rust/`
([ATT-145](https://openproject.home.romaine.life/wp/ATT-145)), `loaded(dirs, name)` and
`loaded_here(name)`, which the Rust claude-pane takes. The Go stays beside it while tmux-strip's
Go imports it.

```toml
claudeplugin = { git = "https://forgejo.romaine.life/ordos/claudeplugin", tag = "<this repo's newest tag>" }
```

## Testing

`go test ./...` and `cargo test`. The comparison with the Go: `CMP_DIR=<folder> go test ./compare`
records the Go's answers (2,210 cases, with the host's list separator, so Windows and Linux
each record their own), then `CMP_DIR=<folder> cargo test --test compare -- --nocapture` runs
each through the Rust and fails on any difference.

## Shipping

A library: the `release-module` topic in
[pipeline-templates](https://forgejo.romaine.life/romaine-life/pipeline-templates)' `fleet.json`
tags each merge that changes the code, and every fleet repository whose `go.mod` requires it
gets a take-up. Forgejo pushes it to its public GitHub copy, which `proxy.golang.org` serves to
builds outside CI.
