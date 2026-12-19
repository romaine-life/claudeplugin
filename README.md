# claudeplugin

> A library of [ix](https://forgejo.romaine.life/ix/ix), the world: ix is its first consumer,
> and what ix needs decides a change here.

The Claude Code plugin of a session ix runs: the world's hooks (claude-pane's, strip's,
owner-guard's, claude-harness's scratchpad) and the MCP servers (ix's own tools, ix/claude-tools, and tuimail's), each a request to ix's own port,
`127.0.0.1:9422`. Nothing in it starts a process of `ix.exe` (kb `outside-calls-ix-over-the-network`,
`claude-acts-through-ix`).

**Over the Claude service.** A session ix runs is a process of the Claude service on the cluster (ix/claude-call; kb
`claude-service-honored-guest`). claude-call sends the plugin's files in its START with `127.0.0.1:9422` written
`{relay}`, the session's relay in the pod, so each request comes back over the session's own stream and is answered
by ix/roles' handlers of the port called directly, the key checked as here. The files themselves still spell ix's
port, which claude-call writes as the relay as it sends them.

**Only a session ix starts has it.** Whoever starts Claude writes the folder with
`claudeplugin_write`, names it with `--plugin-dir`, and gives Claude two variables, as claude-harness does:
- `IX_CLAUDE_KEY`, a key made for that session alone (`claudeplugin_key_make`). Each request sends it as
  `Authorization: Bearer <key>`, and the port answers nothing without it (kb `ix-takes-no-anonymous-calls`).
  ix keeps only its hash. The key ends with the session's Claude. On the Claude service it is START's own field, which
  the service gives that Claude alone (and checks at its relay); a move resumes the session with a new key, as that
  Claude is a new one. Any program that can read Claude's environment can read it, so it allows only what
  the plugin asks for, for that session.
- `CLAUDE_HARNESS_SESSION`, the session its pane is marked with, which a command of Claude's finds its
  window by.

The plugin is never put among the folders of `CLAUDE_CODE_PLUGIN_DIRS`, which every Claude session on the PC
loads, Claude desktop's too: ix's tools aren't wired into a session outside it (kb
`should-ix-tool-guard-run-session-outside`).

| Call | What it does |
| --- | --- |
| `claudeplugin_write(str folder, struct error *err)` | Makes `folder` the plugin's, writing only what differs |
| `claudeplugin_files(size_t *count)` | The files, built in from `plugin/` |
| `claudeplugin_hook_at(str path)` | Which app, with which words, answers a hook's path; `nullptr` for any other |
| `claudeplugin_hooks(size_t *count)` | The whole table |
| `claudeplugin_key_make`, `_take`, `_end` | A session's key made, known again after a move, and ended |
| `claudeplugin_key_session(str authorization, struct buf *session)` | The session whose key a request carries |

## Hooks over HTTP

From [Claude Code's hooks reference](https://code.claude.com/docs/en/hooks):

- An HTTP hook POSTs the event's JSON. A 2xx with an empty body is success, and a 2xx with a JSON
  object is read as a command hook's output. Any other answer, or none, is an error that stops
  nothing. So an app refuses a call in its JSON, never by an exit code.
- A header's `$NAME` is filled from Claude's environment only when the hook's `allowedEnvVars` lists it.
  [An MCP server's](https://code.claude.com/docs/en/mcp) is written `${NAME}` and needs no list. Claude Code
  reads its own and the cloud providers' credential variables as empty there; `IX_CLAUDE_KEY` is none of them.
- `SessionStart` and `Setup` take no HTTP hook. What a session needs at its start is its starter's, or
  is done at its first prompt: claude-pane's `prompt` names the pane's session, and claude-harness's
  scratchpad is told with it.
- An HTTP hook can't be `async`. The table's `answer_first` is ix's side of that: the port answers,
  then the app runs.
- A `SessionEnd` hook has 1.5 s, and a plugin's own `timeout` doesn't raise it, so those answer first.

## Testing

Its test checks each URL in `plugin/hooks/hooks.json` against the table, both ways, checks that each sends the key, writes the folder, and takes a key through its life.
