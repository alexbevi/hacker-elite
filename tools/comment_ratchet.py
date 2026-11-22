#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Reject new C/C++ comments and retire allowances when comments disappear."""

import argparse
from bisect import bisect_right
from collections import Counter
from hashlib import sha256
import json
from pathlib import Path, PurePosixPath
import re
import sys

ROOT = Path(__file__).resolve().parents[1]
BASELINE = Path("tools/comment_baseline.json")
SPDX = "// SPDX-License-Identifier: GPL-3.0-or-later"
TOKENS = re.compile(
    r"^[ \t]*\#[ \t]*(?:include(?:_next)?|import)[ \t]*<[^>\n]*>"
    r'|(?P<raw>(?:u8|u|U|L)?R"(?P<delimiter>[^()\\ \t\v\f\n]{0,16})\()'
    r'|"(?:\\[^\n]|[^"\\\n])*"'
    r"|'(?:\\[^\n]|[^'\\\n])*'"
    r"|(?:[0-9]|\.[0-9])(?:[\w.]|'\w|(?<=[EePp])[+-])*"
    r"|[a-zA-Z_]\w*"
    r"|(?P<comment>//[^\n]*|/\*(?s:.*?)\*/)",
    re.MULTILINE,
)


def comment_spans(source):
    pieces = source.split("\\\n")
    logical_splices, physical_splices = [], []
    length = 0
    for piece in pieces[:-1]:
        length += len(piece)
        physical_splices.append(length + 2 * len(logical_splices))
        logical_splices.append(length)
    logical = "".join(pieces)

    def physical_position(index):
        return index + 2 * bisect_right(logical_splices, index)

    position = 0
    while token := TOKENS.search(logical, position):
        position = token.end()
        if token.lastgroup == "raw":
            closing = ')' + token["delimiter"] + '"'
            end = source.find(closing, physical_position(position))
            if end == -1:
                raise ValueError("unterminated C++ raw string")
            end += len(closing)
            position = end - 2 * bisect_right(physical_splices, end - 1)
        elif token.lastgroup == "comment":
            end = physical_position(position)
            if token["comment"].startswith("/*"):
                end = physical_position(position - 1) + 1
            yield physical_position(token.start()), end


def comments(path):
    source = path.read_text(encoding="utf-8")
    for start, end in comment_spans(source):
        comment = source[start:end]
        if start == 0 and comment == SPDX:
            continue
        yield source.count("\n", 0, start) + 1, sha256(comment.encode("utf-8")).hexdigest()


def check(root, prune):
    baseline = root / BASELINE
    allowed = json.loads(baseline.read_text(encoding="utf-8"))
    if not isinstance(allowed, dict) or not allowed:
        raise ValueError("the baseline must map at least one checked source file to its allowances")

    current = {}
    violations = False
    for name, allowance in allowed.items():
        path = PurePosixPath(name)
        if (path.is_absolute() or ".." in path.parts or path.as_posix() != name
                or path.suffix not in {".c", ".cpp", ".def", ".h"}):
            raise ValueError(f"invalid checked source path {name!r}")
        if not isinstance(allowance, dict) or any(
            not re.fullmatch(r"[0-9a-f]{64}", digest) or type(count) is not int or count < 1
            for digest, count in allowance.items()
        ):
            raise ValueError(f"invalid comment allowances for {name}")

        seen = Counter()
        for line, digest in comments(root / name):
            seen[digest] += 1
            if seen[digest] > allowance.get(digest, 0):
                print(f"{name}:{line}: new or edited comment. Remove it or put the decision in an ADR.",
                      file=sys.stderr)
                violations = True
        current[name] = dict(seen)

    if violations:
        return 1
    if current != allowed:
        if not prune:
            print("Comment allowances can shrink. Run python3 tools/comment_ratchet.py --prune.",
                  file=sys.stderr)
            return 1
        baseline.write_text(json.dumps(current, indent=2, sort_keys=True) + "\n", encoding="utf-8")
    print(f"Checked {len(current)} C/C++ files and {sum(sum(counts.values()) for counts in current.values())} legacy comments.")
    return 0


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--prune", action="store_true", help="Drop allowances for deleted comments")
    args = parser.parse_args()
    try:
        return check(ROOT, args.prune)
    except (OSError, ValueError) as error:
        print(f"comment ratchet: {error}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    sys.exit(main())
