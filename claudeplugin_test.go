package claudeplugin

import (
	"os"
	"testing"
)

func TestLoaded(t *testing.T) {
	sep := string(os.PathListSeparator)
	home := `C:\Program Files\at-home\claude-plugins\at-claude` + sep + `C:\Program Files\at-home\claude-plugins\at-home-tools`
	cases := []struct {
		dirs, name string
		want       bool
	}{
		{home, "at-home-tools", true},
		{home, "agent-tools", false},
		{home + sep + `C:\Program Files\at-home\claude-plugins\agent-tools\`, "agent-tools", true},
		{home + sep + `C:/Program Files/at-home/claude-plugins/Agent-Tools`, "agent-tools", true},
		{`C:\x\not-agent-tools`, "agent-tools", false},
		{"", "agent-tools", false},
		{home, "", false},
		{sep + " " + sep, "agent-tools", false},
	}
	for _, c := range cases {
		if got := Loaded(c.dirs, c.name); got != c.want {
			t.Errorf("Loaded(%q, %q) = %v, want %v", c.dirs, c.name, got, c.want)
		}
	}
}

func TestLoadedHere(t *testing.T) {
	t.Setenv(Dirs, `C:\p\agent-tools`)
	if !LoadedHere("agent-tools") || LoadedHere("at-home-tools") {
		t.Fatal("LoadedHere doesn't read " + Dirs)
	}
}
