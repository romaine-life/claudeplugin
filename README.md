# claudeplugin

> A library of [ix](https://forgejo.romaine.life/ix/ix), the world: ix is its first consumer,
> and what ix needs decides a change here.

The Claude Code plugin of a session ix runs: the world's hooks (claude-pane's, strip's,
owner-guard's, claude-harness's scratchpad) and tuimail's MCP server, each a request to ix's own port,
`127.0.0.1:9422`. Nothing in it starts a process of `ix.exe` (kb `outside-calls-ix-over-the-network`,
`claude-acts-through-ix`).

**Only a session ix starts has it.** Whoever starts Claude writes the folder with
`claudeplugin_write`, names it with `--plugin-dir`, and gives Claude `CLAUDE_HARNESS_SESSION`, the
session its pane is marked with, as claude-harness does. Each request carries that in `X-Ix-Claude`,
which is how ix knows the pane, after a `/clear` too. It is never put among
the folders of `CLAUDE_CODE_PLUGIN_DIRS`, which every Claude session on the PC loads, Claude desktop's
too: ix's tools aren't wired into a session outside it (kb `should-ix-tool-guard-run-session-outside`).

| Call | What it does |
| --- | --- |
| `claudeplugin_write(str folder, struct error *err)` | Makes `folder` the plugin's, writing only what differs |
| `claudeplugin_files(size_t *count)` | The files, built in from `plugin/` |
| `claudeplugin_hook_at(str path)` | Which app, with which words, answers a hook's path; `nullptr` for any other |
| `claudeplugin_hooks(size_t *count)` | The whole table |

## Hooks over HTTP

From [Claude Code's hooks reference](https://code.claude.com/docs/en/hooks):

- An HTTP hook POSTs the event's JSON. A 2xx with an empty body is success, and a 2xx with a JSON
  object is read as a command hook's output. Any other answer, or none, is an error that stops
  nothing. So an app refuses a call in its JSON, never by an exit code.
- `SessionStart` and `Setup` take no HTTP hook. What a session needs at its start is its starter's, or
  is done at its first prompt: claude-pane's `prompt` names the pane's session, and claude-harness's
  scratchpad is told with it.
- An HTTP hook can't be `async`. The table's `answer_first` is ix's side of that: the port answers,
  then the app runs.
- A `SessionEnd` hook has 1.5 s, and a plugin's own `timeout` doesn't raise it, so those answer first.

## Testing

Its test checks each URL in `plugin/hooks/hooks.json` against the table, both ways, and writes the folder.
