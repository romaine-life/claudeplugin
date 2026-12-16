// The plugin's files, built in from plugin/, the hooks they name, and the sessions' keys
// (claudeplugin.h).
#include "claudeplugin.h"

#include <platform/core.h>
#include <platform/file.h>
#include <platform/thread.h>

#include <stdio.h>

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

static uint16_t other_port; // 0: the one the files name

void claudeplugin_set_port(uint16_t port) {
    other_port = port;
}

void claudeplugin_server(str name, str path, struct buf *out) {
    // As plugin/.mcp.json has it; the key is the environment's, which Claude Code puts in.
    buf_format(out,
               "{\"mcpServers\":{\"%.*s\":{\"type\":\"http\",\"url\":\"http://127.0.0.1:%d%.*s\",\"headers\":{"
               "\"Authorization\":\"Bearer ${" CLAUDEPLUGIN_KEY "}\"},\"timeout\":660000,\"alwaysLoad\":true}}}",
               (int)name.len, name.ptr, other_port != 0 ? other_port : CLAUDEPLUGIN_PORT, (int)path.len, path.ptr);
}

// bytes with the port the sessions are to call.
static void with_port(str bytes, struct buf *out) {
    char named[32];
    char used[32];
    (void)snprintf(named, sizeof named, "//127.0.0.1:%d/", CLAUDEPLUGIN_PORT);
    (void)snprintf(used, sizeof used, "//127.0.0.1:%d/", other_port != 0 ? other_port : CLAUDEPLUGIN_PORT);
    for (str rest = bytes; rest.len > 0;) {
        size_t at = str_find(rest, str_from(named));
        buf_put(out, str_slice(rest, 0, at));
        if (at < rest.len) {
            buf_put(out, str_from(used));
            at += str_from(named).len;
        }
        rest = str_slice(rest, at, rest.len);
    }
}

STATUS enum status claudeplugin_write(str folder, struct error *err) {
    struct buf path, have, bytes;
    buf_init(&bytes, alloc_heap());
    buf_init(&path, alloc_heap());
    buf_init(&have, alloc_heap());
    enum status st = status_ok;
    for (size_t i = 0; st == status_ok && i < sizeof files / sizeof files[0]; i++) {
        buf_clear(&path);
        platform_path_join(&path, folder, str_from(files[i].path));
        buf_clear(&have);
        buf_clear(&bytes);
        with_port(files[i].bytes, &bytes);
        struct error ignored;
        if (platform_file_read(buf_str(&path), &have, &ignored) == status_ok &&
            str_eq(buf_str(&have), buf_str(&bytes))) {
            continue;
        }
        st = platform_dir_create_all(platform_path_parent(buf_str(&path)), err);
        if (st == status_ok) {
            st = platform_file_replace(buf_str(&path), buf_str(&bytes), err);
        }
    }
    buf_drop(&bytes);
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

// ---- the keys

enum : size_t { KEY_BYTES = 32 };

// A running session's key, by its hash: what comes is hashed and looked up, so a comparison's time says
// nothing of the key.
struct plugin_key {
    struct plugin_key *next;
    struct sha256_digest hash;
    struct buf session;
};

static struct {
    struct platform_mutex lock;
    struct plugin_key *first;
} keys = {.lock = PLATFORM_MUTEX_INIT};

void claudeplugin_key_take(str session, struct sha256_digest hash) {
    // The process's: the app that starts a session may end before it does.
    struct plugin_key *k = ALLOC_ZEROED(alloc_process(), struct plugin_key, 1);
    k->hash = hash;
    buf_init(&k->session, alloc_process());
    buf_put(&k->session, session);
    platform_mutex_lock(&keys.lock);
    k->next = keys.first;
    keys.first = k;
    platform_mutex_unlock(&keys.lock);
}

enum status claudeplugin_key_make(str session, struct buf *key, struct sha256_digest *hash, struct error *err) {
    uint8_t bytes[KEY_BYTES];
    if (platform_random(bytes, sizeof bytes, err) != status_ok) {
        return status_failed;
    }
    size_t start = key->len;
    for (size_t i = 0; i < sizeof bytes; i++) {
        buf_format(key, "%02x", bytes[i]);
    }
    *hash = sha256_str(str_slice(buf_str(key), start, key->len - start));
    claudeplugin_key_take(session, *hash);
    return status_ok;
}

static bool same_hash(const struct sha256_digest *a, const struct sha256_digest *b) {
    return str_eq((str){(const char *)a->bytes, sizeof a->bytes}, (str){(const char *)b->bytes, sizeof b->bytes});
}

void claudeplugin_key_end(struct sha256_digest hash) {
    platform_mutex_lock(&keys.lock);
    struct plugin_key **at = &keys.first;
    while (*at != nullptr && !same_hash(&(*at)->hash, &hash)) {
        at = &(*at)->next;
    }
    struct plugin_key *k = *at;
    if (k != nullptr) {
        *at = k->next;
    }
    platform_mutex_unlock(&keys.lock);
    if (k != nullptr) {
        buf_drop(&k->session);
        ALLOC_DROP(alloc_process(), k, 1);
    }
}

bool claudeplugin_key_session(str authorization, struct buf *session) {
    str bearer = STR("Bearer ");
    if (!str_starts_with(authorization, bearer)) {
        return false;
    }
    return claudeplugin_key_running(sha256_str(str_slice(authorization, bearer.len, authorization.len - bearer.len)),
                                    session);
}

bool claudeplugin_key_running(struct sha256_digest hash, struct buf *session) {
    platform_mutex_lock(&keys.lock);
    const struct plugin_key *k = keys.first;
    while (k != nullptr && !same_hash(&k->hash, &hash)) {
        k = k->next;
    }
    if (k != nullptr) {
        buf_put(session, buf_str(&k->session));
    }
    platform_mutex_unlock(&keys.lock);
    return k != nullptr;
}
