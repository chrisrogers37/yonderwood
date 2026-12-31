"""Check committed pull request changes against their merge base, offline."""
import argparse
import json
import os
import re
import subprocess
import sys


FARM = "Game/Yonderwood/Content/Tuning/farm.json"
LOG = "CHANGELOG.md"
NOTE = re.compile(r"changelog\.d/[a-z0-9]+(?:-[a-z0-9]+)*\.md")


def git(*args):
    env = dict(os.environ, GIT_NO_LAZY_FETCH="1", GIT_ALLOW_PROTOCOL="",
               GIT_OPTIONAL_LOCKS="0", GIT_TERMINAL_PROMPT="0")
    result = subprocess.run(["git", *args], env=env, capture_output=True)
    if result.returncode:
        reason = result.stderr.decode(errors="replace").strip() or "no common ancestor"
        raise RuntimeError(f"git {' '.join(args)} failed. {reason}")
    return result.stdout.decode("utf-8", errors="surrogateescape")


def commit(ref):
    return git("rev-parse", "--verify", "--end-of-options", ref + "^{commit}").strip()


def files(revision):
    """Read only the tracked inputs, never files or symlink targets on disk."""
    result = {}
    for record in git("ls-tree", "-r", "-z", revision, "--", FARM, LOG, "changelog.d").split("\0"):
        if not record:
            continue
        metadata, path = record.split("\t", 1)
        if path in (FARM, LOG) or NOTE.fullmatch(path):
            if not metadata.startswith("100"):
                raise ValueError(f"{path} must be a regular file.")
            result[path] = git("cat-file", "blob", metadata.split()[2])
    return result


def build(snapshot):
    try:
        value = json.loads(snapshot[FARM])["build"]
        if isinstance(value, str) and value and value == value.strip() and value.isprintable():
            return value
    except (KeyError, TypeError, json.JSONDecodeError):
        pass
    raise ValueError(f"{FARM} needs a valid build ID.")


def visible(markdown):
    """Ignore comments, fenced examples and Markdown link definitions."""
    markdown = markdown.replace("\r\n", "\n")
    markdown = re.sub(r"<!--.*?(?:-->|\Z)", "", markdown, flags=re.S)
    markdown = re.sub(r"^ *(~{3,}|`{3,}).*?(?:^ *\1 *$|\Z)", "", markdown, flags=re.M | re.S)
    # Underlined headings end the previous section. Only an explicit ##
    # heading can introduce a build, so mark these as level-one boundaries.
    lines = markdown.splitlines()
    for index, line in enumerate(lines):
        if re.fullmatch(r" {0,3}(?:=+|-+)[ \t]*", line):
            for pos in range(index - 1, -1, -1):
                if not lines[pos].strip() or re.match(r" {0,3}#{1,6}(?:[ \t]|$)", lines[pos]):
                    break
                lines[pos] = "# " + lines[pos]
    markdown = "\n".join(lines)
    return re.sub(r"^ *\[[^]\n]+\]:.*$", "", markdown, flags=re.M)


def words(text):
    text = re.sub(r"\[([^]]*)\]\([^)]*\)", r"\1", text)
    return re.sub(r"[\W_]+", " ", text.casefold()).strip()


def new_prose(body, previous, prior_body=""):
    # Removing words from an existing list is not a new entry.
    original = iter(words(prior_body).split())
    if all(word in original for word in words(body).split()):
        return False
    # Compare against the full history so copying or rewrapping it gains nothing.
    for line in body.splitlines():
        if line.lstrip().startswith("#"):
            continue
        entry = words(line)
        if " " in entry and any(c.isalpha() for c in entry) and f" {entry} " not in previous:
            return True
    return False


def sections(markdown):
    # A level-one or level-two heading ends the preceding release.
    parts = re.split(r"^ {0,3}(#{1,2}(?:[ \t]+.*)?)$", markdown, flags=re.M)
    return [(header[2:].strip(), body) for header, body in zip(parts[1::2], parts[2::2])
            if header.startswith("##")]


def check(base, head):
    head = commit(head)
    base = git("merge-base", commit(base), head).strip()
    changed = git("diff", "--no-ext-diff", "--no-renames", "--name-only", "-z",
                  base, head, "--").split("\0")[:-1]
    old, new = files(base), files(head)
    if LOG in old and LOG not in new:
        raise ValueError(f"Keep {LOG} in the repository.")
    added_notes = sorted(path for path in new.keys() - old.keys() if NOTE.fullmatch(path))
    if not added_notes and all(path.endswith(".md") for path in changed):
        return "Documentation only."

    before = visible(old.get(LOG, ""))
    current = sections(visible(new.get(LOG, "")))
    previous = " " + words(before) + " "
    prior_sections = dict(sections(before))

    if FARM in changed:
        build_id = build(new)
        if FARM not in old or build_id != build(old):
            prefix = build_id + " · "
            matches = [(title, body) for title, body in current if title.startswith(prefix)]
            if len(matches) == 1 and not any(t.startswith(prefix) for t in prior_sections):
                title, body = matches[0]
                if words(title[len(prefix):]) and new_prose(body, previous):
                    return f"New playtest notes for {build_id}."
            raise ValueError(f"Add a new '## {prefix}Title' section to {LOG} with new playtest prose.")

    for title, body in current:
        if words(title) and (title not in prior_sections or title == "Unreleased"):
            if new_prose(body, previous, prior_sections.get(title, "")):
                return f"New entry in {LOG}."

    for path, note in old.items():
        if NOTE.fullmatch(path):
            previous += words(visible(note)) + " "
    for path in added_notes:
        if new_prose(visible(new[path]), previous):
            return f"New note in {path}."
    raise ValueError(f"Add a new entry in {LOG} or describe the change in a new changelog.d/<slug>.md.")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--base", required=True, help="Local target branch or commit")
    parser.add_argument("--head", default="HEAD", help="Local topic commit (default HEAD)")
    args = parser.parse_args()
    try:
        print(check(args.base, args.head))
    except ValueError as error:
        print(error, file=sys.stderr)
        return 1
    except (OSError, RuntimeError) as error:
        print(error, file=sys.stderr)
        return 2
    return 0


if __name__ == "__main__":
    sys.exit(main())
