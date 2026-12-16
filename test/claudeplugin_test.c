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
    // Each hook is one HTTP request with the key the port asks for, and nothing else.
    CHECK(urls > 0);
    CHECK_EQ(count_of(hooks, STR("\"type\": ")), urls);
    CHECK_EQ(count_of(hooks, STR("\"type\": \"http\"")), urls);
    CHECK_EQ(count_of(hooks, STR("\"Authorization\": \"Bearer $" CLAUDEPLUGIN_KEY "\"")), urls);
    // Claude Code leaves a variable out of a header unless the hook lists it.
    CHECK_EQ(count_of(hooks, STR("\"" CLAUDEPLUGIN_KEY "\"")), urls);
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
    CHECK_EQ(count_of(mcp, str_from(base)), (size_t)2);
    CHECK_EQ(count_of(mcp, STR("\"Authorization\": \"Bearer ${" CLAUDEPLUGIN_KEY "}\"")), (size_t)2);
    CHECK_EQ(count_of(mcp, STR("\"command\"")), (size_t)0);
}

// A test world's sessions call its own port, never the PC's ix.
TEST(a_test_worlds_files_name_its_port) {
    struct buf folder, path, have;
    buf_init(&folder, alloc_heap());
    buf_init(&path, alloc_heap());
    buf_init(&have, alloc_heap());
    platform_temp_dir(&folder);
    buf_format(&folder, "/claudeplugin-port-%u", (unsigned)platform_process_id());
    struct error err;
    claudeplugin_set_port(19432);
    CHECK(claudeplugin_write(buf_str(&folder), &err) == status_ok);
    claudeplugin_set_port(0);
    size_t n = 0;
    const struct claudeplugin_file *files = claudeplugin_files(&n);
    for (size_t i = 0; i < n; i++) {
        buf_clear(&path);
        platform_path_join(&path, buf_str(&folder), str_from(files[i].path));
        buf_clear(&have);
        CHECK(platform_file_read(buf_str(&path), &have, &err) == status_ok);
        CHECK_EQ(count_of(buf_str(&have), STR("127.0.0.1:19432/")), count_of(files[i].bytes, STR("127.0.0.1:9422/")));
        CHECK_EQ(count_of(buf_str(&have), STR(":9422")), (size_t)0);
    }
    CHECK(platform_dir_remove_all(buf_str(&folder), &err) == status_ok);
    buf_drop(&have);
    buf_drop(&path);
    buf_drop(&folder);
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

// The session whose key header carries; "" for none.
static void session_of(const char *header, str key, struct buf *out) {
    struct buf text;
    buf_init(&text, alloc_heap());
    buf_format(&text, "%s%.*s", header, (int)key.len, key.ptr);
    buf_clear(out);
    EXPECT_EQ(claudeplugin_key_session(buf_str(&text), out), out->len > 0);
    buf_drop(&text);
}

TEST(a_key_is_its_sessions_until_that_session_ends) {
    struct buf one, two, said;
    buf_init(&one, alloc_heap());
    buf_init(&two, alloc_heap());
    buf_init(&said, alloc_heap());
    struct sha256_digest one_hash, two_hash;
    struct error err;
    CHECK(claudeplugin_key_make(STR("s-1"), &one, &one_hash, &err) == status_ok);
    CHECK(claudeplugin_key_make(STR("s-2"), &two, &two_hash, &err) == status_ok);
    EXPECT_EQ(one.len, (size_t)64);
    EXPECT(!str_eq(buf_str(&one), buf_str(&two)));
    session_of("Bearer ", buf_str(&one), &said);
    EXPECT_STR_EQ(buf_str(&said), STR("s-1"));
    session_of("Bearer ", buf_str(&two), &said);
    EXPECT_STR_EQ(buf_str(&said), STR("s-2"));
    // No key, a part of one, one under another scheme, the variable's own name, and the hash, which is no key.
    session_of("", buf_str(&one), &said);
    EXPECT_EQ(said.len, (size_t)0);
    session_of("Bearer ", str_slice(buf_str(&one), 0, 63), &said);
    EXPECT_EQ(said.len, (size_t)0);
    session_of("Basic ", buf_str(&one), &said);
    EXPECT_EQ(said.len, (size_t)0);
    session_of("Bearer ", STR("${" CLAUDEPLUGIN_KEY "}"), &said);
    EXPECT_EQ(said.len, (size_t)0);
    str hex = sha256_digest_hex(alloc_heap(), one_hash);
    session_of("Bearer ", hex, &said);
    EXPECT_EQ(said.len, (size_t)0);
    ALLOC_DROP(alloc_heap(), (char *)hex.ptr, hex.len);
    // Ended, it is nobody's; a new build that takes its hash knows it again.
    claudeplugin_key_end(one_hash);
    session_of("Bearer ", buf_str(&one), &said);
    EXPECT_EQ(said.len, (size_t)0);
    session_of("Bearer ", buf_str(&two), &said);
    EXPECT_STR_EQ(buf_str(&said), STR("s-2"));
    claudeplugin_key_take(STR("s-1"), one_hash);
    session_of("Bearer ", buf_str(&one), &said);
    EXPECT_STR_EQ(buf_str(&said), STR("s-1"));
    claudeplugin_key_end(one_hash);
    claudeplugin_key_end(two_hash);
    buf_drop(&said);
    buf_drop(&two);
    buf_drop(&one);
}
