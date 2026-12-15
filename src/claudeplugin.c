// The plugin's files, built in from plugin/, and the hooks they name (claudeplugin.h).
#include "claudeplugin.h"

#include <platform/file.h>

static const char plugin_json[] = {
#embed "../plugin/.claude-plugin/plugin.json"
};
static const char hooks_json[] = {
#embed "../plugin/hooks/hooks.json"
};
static const char mcp_json[] = {
#embed "../plugin/.mcp.json"
};

static const struct claudeplugin_file files[] = {
    {".claude-plugin/plugin.json", {plugin_json, sizeof plugin_json}},
    {"hooks/hooks.json", {hooks_json, sizeof hooks_json}},
    {".mcp.json", {mcp_json, sizeof mcp_json}},
};

const struct claudeplugin_file *claudeplugin_files(size_t *count) {
    *count = sizeof files / sizeof files[0];
    return files;
}

STATUS enum status claudeplugin_write(str folder, struct error *err) {
    struct buf path, have;
    buf_init(&path, alloc_heap());
    buf_init(&have, alloc_heap());
    enum status st = status_ok;
    for (size_t i = 0; st == status_ok && i < sizeof files / sizeof files[0]; i++) {
        buf_clear(&path);
        platform_path_join(&path, folder, str_from(files[i].path));
        buf_clear(&have);
        struct error ignored;
        if (platform_file_read(buf_str(&path), &have, &ignored) == status_ok &&
            str_eq(buf_str(&have), files[i].bytes)) {
            continue;
        }
        st = platform_dir_create_all(platform_path_parent(buf_str(&path)), err);
        if (st == status_ok) {
            st = platform_file_replace(buf_str(&path), files[i].bytes, err);
        }
    }
    buf_drop(&have);
    buf_drop(&path);
    return st;
}

#define HOOK(a, at, first, ...)                                                                                \
    {.path = "/claude/hook/" a "/" at,                                                                         \
     .app = (a),                                                                                               \
     .words = {__VA_ARGS__},                                                                                   \
     .word_count = sizeof((const char *[]){__VA_ARGS__}) / sizeof(const char *),                               \
     .answer_first = (first)}

static const struct claudeplugin_hook hooks[] = {
    HOOK("claude-harness", "scratch", false, "scratch-hook"),
    HOOK("claude-harness", "scratch-end", true, "scratch-hook"),
    HOOK("claude-pane", "prompt", false, "prompt"),
    HOOK("claude-pane", "tool", false, "tool"),
    HOOK("claude-pane", "working", false, "working"),
    HOOK("claude-pane", "tool-failed", false, "tool-failed"),
    HOOK("claude-pane", "notify", false, "notify"),
    HOOK("claude-pane", "waiting", false, "waiting"),
    HOOK("claude-pane", "stop", false, "stop"),
    HOOK("claude-pane", "end", true, "end"),
    HOOK("claude-pane", "forget", true, "forget"),
    HOOK("strip", "prompt", false, "prompt"),
    HOOK("strip", "note", true, "note"),
    HOOK("owner-guard", "call", false, "claude-hook", "--record"),
};

const struct claudeplugin_hook *claudeplugin_hooks(size_t *count) {
    *count = sizeof hooks / sizeof hooks[0];
    return hooks;
}

const struct claudeplugin_hook *claudeplugin_hook_at(str path) {
    for (size_t i = 0; i < sizeof hooks / sizeof hooks[0]; i++) {
        if (str_eq(str_from(hooks[i].path), path)) {
            return &hooks[i];
        }
    }
    return nullptr;
}
