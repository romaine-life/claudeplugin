// The plugin's files: each hook a POST to ix's port that the port's table answers, no command, no
// event that takes no HTTP hook; and the folder written, left alone when it is right, and put right.
#include "claudeplugin.h"

#include <test_harness.h>
#include <platform.h>
#include <stdio.h>
#include <string.h>

static str file_named(const char *path) {
    size_t n = 0;
    const struct claudeplugin_file *files = claudeplugin_files(&n);
    for (size_t i = 0; i < n; i++) {
        if (strcmp(files[i].path, path) == 0) {
            return files[i].bytes;
        }
    }
    return STR("");
}

static size_t count_of(str text, str part) {
    size_t n = 0;
    for (size_t i = 0; i + part.len <= text.len; i++) {
        n += str_eq(str_slice(text, i, part.len), part) ? 1 : 0;
    }
    return n;
}

TEST(every_hook_is_one_the_port_answers) {
    char base[64];
    snprintf(base, sizeof base, "\"url\": \"http://127.0.0.1:%d", CLAUDEPLUGIN_PORT);
    str start = str_from(base);
    str hooks = file_named("hooks/hooks.json");
    size_t urls = 0, count = 0;
    const struct claudeplugin_hook *table = claudeplugin_hooks(&count);
    CHECK(count <= 32);
    bool named[32] = {0};
    for (size_t i = 0; i + start.len <= hooks.len; i++) {
        if (!str_eq(str_slice(hooks, i, start.len), start)) {
            continue;
        }
        str rest = str_slice(hooks, i + start.len, hooks.len - i - start.len);
        str path = str_slice(rest, 0, str_find(rest, STR("\"")));
        const struct claudeplugin_hook *h = claudeplugin_hook_at(path);
        CHECK(h != nullptr);
        CHECK(h->word_count >= 1 && h->word_count <= CLAUDEPLUGIN_WORDS);
        CHECK(str_find(path, str_from(h->app)) < path.len);
        for (size_t k = 0; k < count; k++) {
            if (&table[k] == h) {
                named[k] = true;
            }
        }
        urls++;
    }
    for (size_t i = 0; i < count; i++) {
        EXPECT(named[i]);
    }
    // Each hook is one HTTP request with the header the port asks for, and nothing else.
    CHECK(urls > 0);
    CHECK_EQ(count_of(hooks, STR("\"type\": ")), urls);
    CHECK_EQ(count_of(hooks, STR("\"type\": \"http\"")), urls);
    CHECK_EQ(count_of(hooks, STR("\"X-Ix\": ")), urls);
    CHECK_EQ(count_of(hooks, STR("\"" CLAUDEPLUGIN_HEADER "\": \"$" CLAUDEPLUGIN_SESSION "\"")), urls);
    CHECK_EQ(count_of(hooks, STR("\"command\"")), (size_t)0);
    // Claude Code runs no HTTP hook on these two.
    CHECK_EQ(count_of(hooks, STR("\"SessionStart\"")), (size_t)0);
    CHECK_EQ(count_of(hooks, STR("\"Setup\"")), (size_t)0);
    CHECK(claudeplugin_hook_at(STR("/claude/hook/kb/search")) == nullptr);
    CHECK(claudeplugin_hook_at(STR("")) == nullptr);
}

TEST(the_mcp_servers_are_the_ports) {
    str mcp = file_named(".mcp.json");
    char base[64];
    snprintf(base, sizeof base, "\"url\": \"http://127.0.0.1:%d/claude/mcp/", CLAUDEPLUGIN_PORT);
    CHECK_EQ(count_of(mcp, str_from(base)), (size_t)1);
    CHECK_EQ(count_of(mcp, STR("\"" CLAUDEPLUGIN_HEADER "\": \"${" CLAUDEPLUGIN_SESSION "}\"")), (size_t)1);
    CHECK_EQ(count_of(mcp, STR("\"command\"")), (size_t)0);
}

TEST(the_folder_is_written_and_put_right) {
    struct buf folder, path, have;
    buf_init(&folder, alloc_heap());
    buf_init(&path, alloc_heap());
    buf_init(&have, alloc_heap());
    platform_temp_dir(&folder);
    buf_format(&folder, "/claudeplugin-test-%u", (unsigned)platform_process_id());
    struct error err;
    CHECK(claudeplugin_write(buf_str(&folder), &err) == status_ok);
    size_t n = 0;
    const struct claudeplugin_file *files = claudeplugin_files(&n);
    for (int pass = 0; pass < 2; pass++) {
        for (size_t i = 0; i < n; i++) {
            buf_clear(&path);
            platform_path_join(&path, buf_str(&folder), str_from(files[i].path));
            buf_clear(&have);
            CHECK(platform_file_read(buf_str(&path), &have, &err) == status_ok);
            CHECK(str_eq(buf_str(&have), files[i].bytes));
        }
        // The last file, changed, is the plugin's again.
        CHECK(platform_file_write(buf_str(&path), STR("{}"), &err) == status_ok);
        CHECK(claudeplugin_write(buf_str(&folder), &err) == status_ok);
    }
    CHECK(platform_dir_remove_all(buf_str(&folder), &err) == status_ok);
    buf_drop(&have);
    buf_drop(&path);
    buf_drop(&folder);
}
