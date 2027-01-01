"""Count literal includes through project files, treating engine headers as leaves.

Conditional branches count together. This is a source inventory, not a compiler
dependency list or an estimate of build time.
"""
import argparse
from pathlib import Path
import posixpath
import re


MODULE = Path(__file__).resolve().parents[1] / "Game/Yonderwood/Source/Yonderwood"
# Preserve quoted strings while removing comments, including multiline comments.
TOKENS = re.compile(r'"(?:\\.|[^"\\\n])*"|//[^\n]*|/\*.*?\*/', re.DOTALL)
INCLUDE = re.compile(r'^[ \t]*#[ \t]*include[ \t]*[<"]([^>"\n]+)[>"]', re.MULTILINE)


def graph(root):
    """Map module-relative filenames to their immediate includes."""
    paths = {path.relative_to(root).as_posix(): path for path in root.rglob("*")
             if path.suffix in {".cpp", ".h", ".hpp", ".inl"} and path.is_file()}
    edges = {}
    for name, path in paths.items():
        source = path.read_text(encoding="utf-8-sig").replace("\\\n", "")
        source = TOKENS.sub(lambda m: " " if m[0].startswith("/") else m[0], source)
        edges[name] = set()
        for target in INCLUDE.findall(source):
            target = posixpath.normpath(target.replace("\\", "/"))
            nearby = posixpath.normpath(posixpath.join(posixpath.dirname(name), target))
            edges[name].add(nearby if nearby in paths else target)
    return edges


def reach(edges, name):
    """Return all reachable includes, excluding the start even for cycles."""
    seen = {name}
    pending = [name]
    while pending:
        for target in edges.get(pending.pop(), ()):
            if target not in seen:
                pending.append(target)
                seen.add(target)
    return seen - {name}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("module", nargs="?", type=Path, default=MODULE)
    edges = graph(parser.parse_args().module)
    units = {name: reach(edges, name) for name in edges if name.endswith(".cpp")}
    if not units:
        parser.error("no .cpp files found in the module")
    print(f"{len(units)} cpp files, {len(edges) - len(units)} headers, "
          f"{sum(len(v & edges.keys()) for v in edges.values())} local direct edges, "
          f"{sum(map(len, edges.values()))} including external leaves")
    for header in ("Evening.h", "Dom/JsonObject.h"):
        direct = sum(header in edges[name] for name in units)
        total = sum(header in targets for targets in units.values())
        print(f"{header}: {direct} direct, {total} including transitive (of {len(units)} cpp files)")
    local = units.get("Wayfinding.cpp", set()) & edges.keys()
    print(f"Wayfinding.cpp reaches {len(local)} project headers: {', '.join(sorted(local))}")


if __name__ == "__main__":
    main()
