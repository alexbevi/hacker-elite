#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Check or refresh the coverage summary in AUDIT.md."""

import argparse
from collections import Counter
from pathlib import Path
import re
import sys

AUDIT = Path(__file__).resolve().parents[1] / "AUDIT.md"
START = "<!-- audit-coverage:start -->"
END = "<!-- audit-coverage:end -->"
MAX_SCOPE_WORDS = 45


def table(text, heading):
    headers = [line for line in text.splitlines() if line.startswith(heading)]
    if len(headers) != 1:
        raise ValueError(f"expected one table starting with {heading}")
    block, _, remainder = text.split(headers[0], 1)[1].strip().partition("\n\n")
    if re.match(r"\|\s*\d", remainder.lstrip()):
        raise ValueError(f"unexpected break in {heading}")
    lines = block.splitlines()
    if len(lines) < 2 or not lines[0].startswith("| ---"):
        raise ValueError(f"missing separator or data in {heading}")
    for line in lines[1:]:
        if not line.startswith("|") or not line.endswith("|"):
            raise ValueError(f"malformed row in {heading}: {line[:60]}")
        yield [cell.strip() for cell in line[1:-1].split("|", 3)]


def summary(text):
    states = {}
    for key, name, state, scope in table(text, "| # | Capability |"):
        number = int(key)
        if number <= 0 or number in states:
            raise ValueError(f"invalid or duplicate capability ID {number}")
        if state not in {"Done", "Partial", "Open", "Excluded"}:
            raise ValueError(f"unknown status for row {number}: {state}")
        visible_scope = re.sub(r"\[([^\]]+)\]\([^)]*\)", r"\1", scope)
        if len(visible_scope.split()) > MAX_SCOPE_WORDS:
            raise ValueError(
                f"row {number} ({name}) exceeds {MAX_SCOPE_WORDS} words. "
                "Summarize playable scope and the main gap, and link to details."
            )
        states[number] = state

    pending = {n for n, state in states.items() if state == "Partial"}
    counts = Counter(states.values())
    done = counts["Done"]
    supported = len(states) - counts["Excluded"]
    if not supported:
        raise ValueError("no supported capabilities")

    points = done * 100
    for rate, scope, ids in table(text, "| Partial credit |"):
        weight = int(rate.removesuffix("%"))
        if not rate.endswith("%") or not 0 < weight < 100:
            raise ValueError(f"invalid partial credit: {rate}")
        if ids == "-":
            continue
        for number in map(int, ids.split(",")):
            if number not in pending:
                raise ValueError(f"duplicate or non-Partial credit for row {number}")
            pending.remove(number)
            points += weight
    if pending:
        raise ValueError(f"missing partial credit for rows {sorted(pending)}")

    strict = (100 * done + supported // 2) // supported
    playable = (points + supported // 2) // supported
    return f"""| Measure | Coverage | How it is counted |
| --- | ---: | --- |
| Strict completion | **{strict}%** | {done} of {supported} supported capabilities are Done. |
| Estimated playable coverage | **≈{playable}%** | Partial credit brings the total to {points / 100:.2f} of {supported}. |

**{done} Done, {counts['Partial']} Partial, {counts['Open']} Open.**"""


def refresh(path, write):
    text = path.read_text(encoding="utf-8")
    if text.count(START) != 1 or text.count(END) != 1 or text.index(START) >= text.index(END):
        raise ValueError("expected one ordered pair of audit coverage markers")
    before, _, rest = text.partition(START)
    _, _, after = rest.partition(END)
    updated = f"{before}{START}\n\n{summary(after)}\n\n{END}{after}"
    if updated != text:
        if not write:
            raise ValueError("stale coverage. Run python3 tools/audit_coverage.py --write")
        path.write_text(updated, encoding="utf-8")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--write", action="store_true", help="update the summary in place")
    args = parser.parse_args()
    try:
        refresh(AUDIT, args.write)
    except (OSError, ValueError) as error:
        sys.exit(f"AUDIT.md: {error}")
