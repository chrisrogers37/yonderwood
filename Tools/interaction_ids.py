"""Named integer expectations for rehearsal fields reply, target and doing."""
import keyword
import re
from pathlib import Path
from types import SimpleNamespace

_HEADER = Path(__file__).resolve().parents[1] / "Game/Yonderwood/Source/Yonderwood/InteractionIds.h"


def load_aim(header: Path) -> SimpleNamespace:
    """Read every member of the standalone C++ enum or fail before running a walk."""
    source = header.read_text(encoding="utf-8")
    bodies = re.findall(r"^\s*enum class Aim\s*\{([^{}]*)\};\s*$", source, re.MULTILINE)
    if len(bodies) != 1 or not bodies[0].strip():
        raise ValueError(f"{header}: expected one nonempty enum class Aim")

    ids = {}
    for line in bodies[0].strip().splitlines():
        member = re.fullmatch(r"\s*([A-Za-z][A-Za-z0-9_]*)\s*=\s*(0|[1-9][0-9]*)\s*,\s*", line)
        if not member:
            raise ValueError(f"{header}: expected an explicit decimal Aim member, got {line!r}")
        name, literal = member.groups()
        if name == "None":
            name = "NONE"  # Python keyword
        value = int(literal)
        if keyword.iskeyword(name) or name in ids or value in ids.values():
            raise ValueError(f"{header}: invalid or duplicate Aim member {line!r}")
        if value > 2**31 - 1 - 8947:  # ObjectNoiseSeed must fit a signed int32.
            raise ValueError(f"{header}: Aim value would overflow the sound seed: {line!r}")
        ids[name] = value
    return SimpleNamespace(**ids)


Aim = load_aim(_HEADER)
