// Package compare records the Go package's answers for the Rust crate's comparison
// (rust/tests/compare.rs, ATT-145): with CMP_DIR set it writes every case and the Go's
// answer to $CMP_DIR/claudeplugin.json; without it, it does nothing. The cases use the
// host's list separator, so Windows and Linux each record their own.
package compare

import (
	"encoding/json"
	"os"
	"path/filepath"
	"testing"

	"forgejo.romaine.life/ordos/claudeplugin"
)

func TestRecord(t *testing.T) {
	dir := os.Getenv("CMP_DIR")
	if dir == "" {
		t.Skip("CMP_DIR not set")
	}
	sep := string(os.PathListSeparator)
	folders := []string{
		`C:\Program Files\at-home\claude-plugins\agent-tools`,
		`C:\Program Files\at-home\claude-plugins\agent-tools\`,
		`C:/Program Files/at-home/claude-plugins/Agent-Tools//`,
		`"C:\Program Files\at-home\claude-plugins\agent-tools"`,
		`"C:\Program Files;x\agent-tools"`,
		`"C:\a"b\agent-tools`,
		` agent-tools `,
		"\tagent-tools\u00a0",
		`/home/n/.claude/plugins/agent-tools`,
		`agent-tools`,
		`AGENT-TOOLS`,
		`agent-tool`,
		`C:\x\not-agent-tools`,
		`\\NelsonNAS\files\plugins\at-claude`,
		`at-claude\`,
		`\`,
		`/`,
		` `,
		``,
		`C:\p\K-tools`,
		"C:\\p\\\u212a-tools",
		`C:\p\ſtrip`,
		`C:\p\straße`,
		`x\agent-tools\sub`,
	}
	names := []string{"agent-tools", "at-claude", "", "k-tools", "strip", "STRASSE", "straße", "agent-tools\\", " ", "sub"}
	type answer struct {
		Dirs   string `json:"dirs"`
		Name   string `json:"name"`
		Loaded bool   `json:"loaded"`
	}
	var cases []answer
	add := func(dirs string) {
		for _, name := range names {
			cases = append(cases, answer{dirs, name, claudeplugin.Loaded(dirs, name)})
		}
	}
	for _, a := range folders {
		add(a)
		for _, b := range folders[:8] {
			add(a + sep + b)
		}
	}
	add(sep + " " + sep)
	add(sep + sep + `C:\p\agent-tools` + sep)
	add(`"` + sep + `agent-tools"`)
	add(`C:\p\at-claude:C:\p\agent-tools`)
	add(`C:\p\at-claude;C:\p\agent-tools`)
	data, err := json.Marshal(cases)
	if err != nil {
		t.Fatal(err)
	}
	if err := os.WriteFile(filepath.Join(dir, "claudeplugin.json"), data, 0o644); err != nil {
		t.Fatal(err)
	}
	t.Logf("%d cases recorded", len(cases))
}
