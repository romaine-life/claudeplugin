// The Rust's test, carried over (the Go's TestLoaded): a folder is named by its last element, in
// any case, under either separator, with a trailing separator or not.
#include "claudeplugin.h"

#include "check.h"

#define SEP_TEXT ((char[]){CLAUDEPLUGIN_LIST_SEPARATOR, '\0'})

struct loaded_case {
    const char *dirs;
    const char *name;
    bool want;
};

int main(void) {
    char home[256], trailing[512], forward[512], blanks[8];
    snprintf(home, sizeof home,
             "C:\\Program Files\\at-home\\claude-plugins\\at-claude%sC:\\Program Files\\at-home\\claude-plugins\\at-home-tools",
             SEP_TEXT);
    snprintf(trailing, sizeof trailing, "%s%sC:\\Program Files\\at-home\\claude-plugins\\agent-tools\\", home, SEP_TEXT);
    snprintf(forward, sizeof forward, "%s%sC:/Program Files/at-home/claude-plugins/Agent-Tools", home, SEP_TEXT);
    snprintf(blanks, sizeof blanks, "%s %s", SEP_TEXT, SEP_TEXT);
    const struct loaded_case cases[] = {
        {home, "at-home-tools", true},
        {home, "agent-tools", false},
        {trailing, "agent-tools", true},
        {forward, "agent-tools", true},
        {"C:\\x\\not-agent-tools", "agent-tools", false},
        {"", "agent-tools", false},
        {home, "", false},
        {blanks, "agent-tools", false},
#ifdef _WIN32
        // A PATH-style list's quotes, as Go's filepath.SplitList read them on Windows.
        {"\"C:\\a;b\\agent-tools\";C:\\x", "agent-tools", true},
        {"C:\\x;\"C:\\a\"\\agent-tools", "agent-tools", true},
#endif
    };
    for (size_t i = 0; i < sizeof cases / sizeof cases[0]; i++) {
        const struct loaded_case *c = &cases[i];
        if (claudeplugin_loaded(str_from(c->dirs), str_from(c->name)) != c->want) {
            fprintf(stderr, "claudeplugin_loaded(\"%s\", \"%s\") is not %s\n", c->dirs, c->name, c->want ? "true" : "false");
            CLAUDEPLUGIN_CHECK(false);
        }
    }
    // This process's own list is read (whatever it holds), and an empty name is still never loaded.
    CLAUDEPLUGIN_CHECK(!claudeplugin_loaded_here(STR("")));
    CLAUDEPLUGIN_CHECK(alloc_live() == 0);
    return check_end("claudeplugin_test");
}
