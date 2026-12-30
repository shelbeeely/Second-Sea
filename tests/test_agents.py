"""Two agents land on one main. In a repository of their own, so nothing here touches the real one."""
import json
import os
from pathlib import Path
import shutil
import subprocess
from tempfile import TemporaryDirectory
import unittest

HERE = Path(__file__).resolve().parents[1]
WHO = dict(os.environ, GIT_AUTHOR_NAME="a", GIT_AUTHOR_EMAIL="a@example.com", GIT_COMMITTER_NAME="a", GIT_COMMITTER_EMAIL="a@example.com",
           GIT_CONFIG_GLOBAL=os.devnull, GIT_CONFIG_NOSYSTEM="1")


class Agents(unittest.TestCase):
    def setUp(self):
        self.folder = TemporaryDirectory()
        self.addCleanup(self.folder.cleanup)
        self.top = Path(self.folder.name)
        self.run_in(self.top, "git", "init", "-q", "--bare", "-b", "main", "hub.git")
        first = self.clone("first", "main")
        shutil.copy(HERE/"agents.py", first)
        shutil.copytree(HERE/".githooks", first/".githooks")
        (first/"Makefile").write_text("syntax:\n\t@! grep -q broken *.h\n")
        self.write(first, "a.h", "1\n2\n3\n4\n5\n6\n7\n8\n9\n")
        self.run_in(first, "git", "push", "-q", "origin", "main")
        self.claude, self.codex = self.clone("one", "claude/sea"), self.clone("two", "codex/sky")

    def run_in(self, where, *command, ok=True):
        run = subprocess.run(command, cwd=where, env=WHO, text=True, capture_output=True)
        self.assertEqual(run.returncode == 0, ok, run.stdout+run.stderr)
        return run.stdout+run.stderr

    def clone(self, name, branch):
        self.run_in(self.top, "git", "clone", "-q", "hub.git", name)
        self.run_in(self.top/name, "git", "checkout", "-q", "-B", branch)
        return self.top/name

    def write(self, where, name, text):
        (where/name).write_text(text)
        self.run_in(where, "git", "add", "-A")
        self.run_in(where, "git", "commit", "-q", "-m", f"{where.name} changes {name}")

    def agents(self, where, *args, ok=True):
        return self.run_in(where, "python3", "agents.py", *args, ok=ok)

    def main(self, name):
        return self.run_in(self.top/"hub.git", "git", "show", f"main:{name}")

    def test_both_keep_their_work(self):
        self.write(self.claude, "a.h", "one\n2\n3\n4\n5\n6\n7\n8\n9\n")
        self.write(self.codex, "a.h", "1\n2\n3\n4\n5\n6\n7\n8\nnine\n")
        self.assertIn("Landed", self.agents(self.claude, "land"))
        self.assertIn("Landed", self.agents(self.codex, "land"))
        self.assertEqual(self.main("a.h"), "one\n2\n3\n4\n5\n6\n7\n8\nnine\n")

    def test_a_race_loses_nothing(self):
        for where in (self.claude, self.codex):
            self.write(where, f"{where.name}.h", "x\n")
        jobs = [subprocess.Popen(["python3", "agents.py", "land"], cwd=w, env=WHO, stdout=subprocess.PIPE, stderr=subprocess.STDOUT) for w in (self.claude, self.codex)]
        said = [j.communicate()[0].decode() for j in jobs]
        self.assertEqual([j.returncode for j in jobs], [0, 0], "\n".join(said))
        self.assertEqual([self.main("one.h"), self.main("two.h")], ["x\n", "x\n"])

    def test_a_collision_is_seen_and_nothing_is_pushed(self):
        self.write(self.claude, "a.h", "claude\n")
        self.write(self.codex, "a.h", "codex\n")
        self.run_in(self.claude, "git", "push", "-q", "origin", "claude/sea")
        said = json.loads(self.agents(self.codex, "hook"))["hookSpecificOutput"]
        self.assertEqual(said["hookEventName"], "SessionStart")
        self.assertIn("COLLIDES with yours in a.h", said["additionalContext"])
        self.agents(self.claude, "land")
        self.assertIn("both change a.h", self.agents(self.codex, "land", ok=False))
        self.assertEqual(self.main("a.h"), "claude\n")
        self.assertEqual((self.codex/"a.h").read_text(), "codex\n")
        self.assertEqual(self.run_in(self.codex, "git", "status", "--porcelain"), "")

    def test_two_halves_that_do_not_fit_stay_out(self):
        self.write(self.claude, "b.h", "broken\n")
        self.assertIn("does not compile", self.agents(self.claude, "land", ok=False))
        self.run_in(self.top/"hub.git", "git", "show", "main:b.h", ok=False)
        self.agents(self.claude, "land", "--unchecked")

    def test_main_cannot_be_forced(self):
        self.write(self.claude, "a.h", "claude\n")
        self.agents(self.claude, "land")
        self.write(self.codex, "a.h", "codex\n")
        self.agents(self.codex, "hook")
        self.assertIn("Refused", self.run_in(self.codex, "git", "push", "--force", "origin", "HEAD:main", ok=False))
        self.assertEqual(self.main("a.h"), "claude\n")

    def test_a_folder_of_its_own(self):
        self.assertIn("codex/title", self.agents(self.codex, "start", "title", "--agent", "codex"))
        self.assertEqual(self.run_in(self.top/"two-title", "git", "branch", "--show-current").strip(), "codex/title")


if __name__ == "__main__":
    unittest.main()
