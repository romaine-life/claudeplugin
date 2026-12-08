// Which Claude Code plugins the window running a hook loaded (claudeplugin.h).
#include "claudeplugin.h"

#include "claudeplugin_os.h"

static bool is_space(char c) {
    return c == ' ' || c == '\t' || c == '\n' || c == '\v' || c == '\f' || c == '\r';
}

static bool is_separator(char c) { return c == '/' || c == '\\'; }

static bool ascii_equal_fold(str a, str b) {
    if (a.len != b.len) {
        return false;
    }
    for (size_t i = 0; i < a.len; i++) {
        char x = a.ptr[i], y = b.ptr[i];
        if (x >= 'A' && x <= 'Z') {
            x = (char)(x - 'A' + 'a');
        }
        if (y >= 'A' && y <= 'Z') {
            y = (char)(y - 'A' + 'a');
        }
        if (x != y) {
            return false;
        }
    }
    return true;
}

// Whether one folder of the list, its quotes already dropped, is called name: trimmed of space,
// then of trailing separators, and its last element under either separator compared.
static bool folder_is(str dir, str name) {
    size_t start = 0, end = dir.len;
    while (start < end && is_space(dir.ptr[start])) {
        start++;
    }
    while (end > start && is_space(dir.ptr[end - 1])) {
        end--;
    }
    while (end > start && is_separator(dir.ptr[end - 1])) {
        end--;
    }
    if (end == start) {
        return false;
    }
    size_t last = end;
    while (last > start && !is_separator(dir.ptr[last - 1])) {
        last--;
    }
    return ascii_equal_fold(str_slice(dir, last, end - last), name);
}

// One entry of the list as it was written: on Windows its double quotes are dropped first.
static bool entry_is(str entry, str name) {
    if (str_find(entry, STR("\"")) == entry.len) {
        return folder_is(entry, name);
    }
    struct buf unquoted;
    buf_init(&unquoted, alloc_heap());
    for (size_t i = 0; i < entry.len; i++) {
        if (entry.ptr[i] != '"') {
            buf_put_byte(&unquoted, entry.ptr[i]);
        }
    }
    bool is = folder_is(buf_str(&unquoted), name);
    buf_drop(&unquoted);
    return is;
}

bool claudeplugin_loaded(str dirs, str name) {
    if (name.len == 0 || dirs.len == 0) {
        return false;
    }
    size_t start = 0;
    bool quoted = false;
    for (size_t i = 0; i <= dirs.len; i++) {
        if (i < dirs.len) {
            char c = dirs.ptr[i];
#ifdef _WIN32
            if (c == '"') {
                quoted = !quoted;
                continue;
            }
#endif
            if (c != CLAUDEPLUGIN_LIST_SEPARATOR || quoted) {
                continue;
            }
        }
        if (entry_is(str_slice(dirs, start, i - start), name)) {
            return true;
        }
        start = i + 1;
    }
    return false;
}

bool claudeplugin_loaded_here(str name) {
    struct buf dirs;
    buf_init(&dirs, alloc_heap());
    claudeplugin_os_getenv(STR(CLAUDEPLUGIN_DIRS), &dirs);
    bool loaded = claudeplugin_loaded(buf_str(&dirs), name);
    buf_drop(&dirs);
    return loaded;
}
