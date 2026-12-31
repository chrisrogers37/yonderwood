"""Exercise the public check against real commits in disposable repositories."""
import json
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest


CHECK = Path(__file__).resolve().with_name("check_changelog.py")
FARM = "Game/Yonderwood/Content/Tuning/farm.json"
CODE = "Game/Yonderwood/Source/Yonderwood/Gate.cpp"
LOG = "CHANGELOG.md"
OLD = "# Playtest notes\n\n## walk-01 · A Walk\n\nThe gate opens quietly.\n"
NEW = "## walk-02 · The Latch\n\nHold E to lift the latch.\n\n"
NOTE = "changelog.d/latch.md"
PENDING = "changelog.d/checks.md"
TEXT = "The latch now responds to the hand control."


class ChangelogTests(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name)
        self.git("init", "-q")
        self.git("config", "user.name", "Test")
        self.git("config", "user.email", "test@example.org")
        self.base = self.commit({FARM: '{"build":"walk-01"}', LOG: OLD,
                                 CODE: "old", PENDING: "Checks catch missing maps."})

    def git(self, *args):
        return subprocess.check_output(["git", *args], cwd=self.root, text=True).strip()

    def commit(self, files):
        for path, content in files.items():
            target = self.root / path
            target.parent.mkdir(parents=True, exist_ok=True)
            if content is None:
                target.unlink()
            else:
                target.write_text(content, encoding="utf-8")
        self.git("add", "-A")
        self.git("commit", "--quiet", "--no-gpg-sign", "-m", "fixture")
        return self.git("rev-parse", "HEAD")

    def check(self, status, base=None, head="HEAD", message=""):
        run = subprocess.run([sys.executable, "-B", str(CHECK), "--base", base or self.base,
                              "--head", head], cwd=self.root, capture_output=True, text=True)
        self.assertEqual(run.returncode, status, run.stdout + run.stderr)
        self.assertIn(message, run.stdout + run.stderr)

    def test_docs_only(self):
        self.commit({"docs/controls.md": "Press E.", "README.md": "Learn the controls."})
        self.check(0)

    def test_source_tools_and_ci_need_notes(self):
        for path in (CODE, "Tools/check.py", ".github/workflows/tests.yml", "Tools/game"):
            with self.subTest(path=path):
                base = self.git("rev-parse", "HEAD")
                self.commit({path: "updated"})
                self.check(1, base, message="changelog.d/")

    def test_deleting_source_or_renaming_to_docs_counts(self):
        self.commit({CODE: None, "docs/snippet.md": "old"})
        self.check(1)

    def test_note_for_unchanged_build_id(self):
        self.commit({FARM: json.dumps({"build": "walk-01", "steps": 2}), NOTE: TEXT})
        self.check(0)

    def test_only_committed_head_counts(self):
        head = self.commit({CODE: "updated"})
        (self.root / NOTE).write_text(TEXT, encoding="utf-8")
        self.check(1)
        self.commit({NOTE: TEXT})
        self.check(1, head=head)
        self.check(0)

    def test_another_branch_cannot_supply_the_note(self):
        upstream = self.commit({NOTE: TEXT})
        self.git("checkout", "--quiet", "-b", "topic", self.base)
        self.commit({CODE: "updated"})
        self.check(1, upstream)
        self.commit({NOTE: TEXT})
        self.check(0, upstream)

    def test_missing_base_or_head_fails(self):
        self.check(2, base="missing-base", message="missing-base")
        self.check(2, head="missing-head", message="missing-head")

    def test_unrelated_histories_fail(self):
        self.git("checkout", "--quiet", "--orphan", "unrelated")
        self.commit({NOTE: TEXT})
        self.check(2, message="merge-base")

    def test_invalid_notes(self):
        self.commit({CODE: "updated"})
        for text in ("", "  ", "# Only a heading", "Another heading\n===",
                     "<!-- words\nmore words -->",
                     "- ---", "[ref]: https://example.org/", "The GATE\nopens quietly!"):
            with self.subTest(text=text):
                self.commit({NOTE: text})
                self.check(1)

    def test_old_or_non_fragment_paths_do_not_count(self):
        self.commit({CODE: "updated", PENDING: TEXT, "changelog.d/README.md": TEXT,
                     "changelog.d/sub/item.md": TEXT, "changelog.d/Bad Name.md": TEXT})
        self.check(1)
        self.commit({PENDING: None, NOTE: "Checks catch missing maps."})
        self.check(1)

    def test_history_edits_are_not_new_entries(self):
        self.commit({CODE: "updated"})
        for log in (OLD.upper(), OLD.replace("quietly.", ""), OLD.split("The gate")[0],
                    OLD.replace("Walk", "Stroll"), OLD + "\n## Empty entry\n<!-- details -->",
                    OLD + "\n## Tools\n**The gate** opens\nquietly!"):
            with self.subTest(log=log):
                self.commit({LOG: log})
                self.check(1)

    def test_new_changelog_section(self):
        self.commit({"Tools/check.py": "updated", LOG: OLD + "\n## Tools\n\n" + TEXT})
        self.check(0)

    def test_existing_unreleased_list_accepts_new_entries(self):
        log = OLD + "\n## Unreleased\n\n- Added a gate.\n- Removed a fence.\n"
        base = self.commit({LOG: log})
        self.commit({CODE: "updated", LOG: log + "- " + TEXT})
        self.check(0, base)

    def test_deleting_words_in_unreleased_is_not_an_entry(self):
        log = OLD + "\n## Unreleased\n\n- Added a wooden gate.\n"
        base = self.commit({LOG: log})
        self.commit({CODE: "updated", LOG: log.replace("wooden ", "")})
        self.check(1, base)

    def test_a_note_cannot_replace_the_changelog(self):
        self.commit({CODE: "updated", LOG: None, NOTE: TEXT})
        self.check(1, message=LOG)

    def test_new_build_requires_its_own_new_prose(self):
        self.commit({FARM: '{"build":"walk-02"}', NOTE: TEXT})
        self.check(1, message="walk-02")
        for section in (NEW.replace("walk-02", "walk-020"), NEW.replace("The Latch", ""),
                        "## walk-02 · Latch\n<!-- hidden -->\n## Tools\n" + TEXT,
                        "## walk-02 · Latch\n\nThe gate opens quietly.\n",
                        "<!--\n" + NEW + "-->\n", "```md\n" + NEW + "```\n"):
            with self.subTest(section=section):
                self.commit({LOG: section + OLD})
                self.check(1, message="walk-02")
        self.commit({LOG: NEW + OLD})
        self.check(0, message="walk-02")

    def test_empty_build_cannot_borrow_prose_from_next_section(self):
        self.commit({FARM: '{"build":"walk-02"}'})
        for heading in ("## Tools", " ## Tools", "  ## Tools", "   ## Tools",
                        "Tools\n-----", "Tools\n=====", "Other changes\nand tools\n-----"):
            with self.subTest(heading=heading):
                section = f"## walk-02 · Latch\n\n{heading}\n\nThe checker is updated.\n"
                self.commit({LOG: section + OLD})
                self.check(1, message="walk-02")

    def test_reused_build_heading_rejected(self):
        base = self.commit({LOG: NEW + OLD})
        self.commit({FARM: '{"build":"walk-02"}', LOG: NEW + TEXT + "\n" + OLD})
        self.check(1, base)

    def test_invalid_tuning_cannot_fall_back_to_a_fragment(self):
        self.commit({NOTE: TEXT})
        for value in ("{", "{}", '{"build":""}', None):
            with self.subTest(value=value):
                self.commit({FARM: value})
                self.check(1, message="farm.json")


if __name__ == "__main__":
    unittest.main()
