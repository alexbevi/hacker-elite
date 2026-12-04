# SPDX-License-Identifier: GPL-3.0-or-later
"""Native hacked-news choices, dates, ordering and failed admission transactions."""
from pathlib import Path
import json
import subprocess
import sys
import tempfile

from catalog_fixture import write_json

GROUPS = {
    "International Social Security Database": [
        "Government social security records compromised",
        "Social security hacked twice in less than a month",
        "Government held Files compromised for the third time",
        ["Government Social Security files accessed again", "Social Security computer once again hacked",
         "Government maintained Social Security documents come under attack again"]],
    "International Academic Database": [
        "Government run academic database hacked", "Academic records hacked again",
        "Government academic database hacked again",
        ["Government embarresed over repeated security failures", "International Academic Database hacked again",
         "Federal Agents investigate Academic Database hacks"]],
    "Global Criminal Database": [
        "Global Criminal Records attacked by hackers", "Criminal Records opened to the public domain",
        "Hackers take advantage of Global Criminal Database",
        ["Global Criminal Database smashed open again", "Government criminal records system hacked yet again",
         "Criminal Records modified by hackers again"]],
    "A Bank": ["A Bank hacked", "A Bank comes under attack again", "A Bank hacked for the third time",
        ["A Bank is hacked again", "A Bank security fails once again", "A Bank is penetrated by hackers again"]],
}


def scaled(seed, bound):
    seed ^= seed >> 13
    seed ^= (seed << 21) & 0xffffffff
    seed ^= seed >> 11
    return seed, ((seed * 0xDEADBF03) & 0x7fffffff) * bound // (1 << 31)


def run(binary, data, base, root, logging=False):
    result = subprocess.run([str(binary), str(data), str(base), str(root), "--news",
        *(["--logging"] if logging else [])], capture_output=True, text=True, timeout=120)
    assert result.returncode == 0, result.stderr
    for private in ["news-private-marker", "admission-private-key", "PLAYER", "NPC Owner", "CODE:"]:
        assert private not in result.stderr, result.stderr
    return json.loads(result.stdout)


def expected(case, value, coverage):
    if case.get("unknown") or case.get("full"):
        assert value == {"error": True}, value
        return
    recent = (case["recent"] + 1 + 2**31) % 2**32 - 2**31
    seed = case["seed"]
    assert value["recent"] == recent
    if case["name"] not in GROUPS:
        assert not value["published"] and value["count"] == 2 and value["seed"] == seed, value
        return
    count = max(1, recent) if 0 <= recent <= 3 else 4
    choices = []
    if count == 4:
        for i in range(3):
            seed, choice = scaled(seed, 3)
            coverage.add((i, choice))
            choices.append(choice)
    outcome = 1
    if case.get("action", 0) >= 8:
        seed, chance = scaled(seed, 100)
        assert chance > 29, "Fixture must stop before mission factory"
        outcome = 2
    assert value["seed"] == seed and value["outcome"] == outcome, (case, value)
    assert value["published"] and value["count"] == 3
    news = value["news"]
    assert news["date"] == value["date"] and news["type"] == 1
    assert news["data1"] == "10.20.30.41" and news["data2"] == " "
    headline = GROUPS[case["name"]][count - 1]
    if choices:
        headline = headline[choices[0]]
    assert news["headline"] == headline, (case, news)
    parts = news["details"].split("\n\n")
    assert len(parts) == 6 and parts[-1] == "", parts
    seconds = value["incident"]
    months = ["January", "February", "March", "April", "May", "June", "July", "August",
              "September", "October", "November", "December"]
    date = (f"{seconds // 3600 % 24:02}:{seconds // 60 % 60:02}.{seconds % 60:02}, "
            f"{seconds // 86400 % 30 + 1} {months[seconds // 2592000 % 12]} {seconds // 31104000 + 1970}")
    assert parts[2] == "This occured on " + date, parts
    if case["name"] == "A Bank" and count == 2:
        assert parts == ["The A Bank computer system has been hacked for the second time.", "",
            "This occured on " + date,
            "It is believed that some unauthorised money transfers were performed by the hackers.",
            "This incident has lead to a fall in investor trust, and  the Bank is currently searching for clues as to the identity of the hackers responsible.", ""]
    if case["name"] == "International Academic Database" and count == 1:
        assert parts[:2] == ["The International Academic Database has been compromised by  malicious hacker.",
            "Until today this system was thought to be secure against this type of attack."]
    if case["name"] == "International Social Security Database" and choices:
        assert parts[1] == [
            "This system has been hacked multiple times in the last month, prompting heavy critisism from some opposition parties.",
            "This is not the first time this has happened; this system has been tampered with more than once recently.",
            "The Government is once again on the defensive as this system seems to be almost wide open to abuse."][choices[1]]
        assert parts[0] == ["Government social security documents have been accessed once again.",
            "Government maintained Social Security documents have come under attack yet again.",
            "The Goverment owned Social Security computer has once again been hacked by an unknown Cyber criminal."][choices[2]]


if __name__ == "__main__":
    binary, data, base = (Path(p).resolve() for p in sys.argv[1:4])
    with tempfile.TemporaryDirectory(prefix="hacker élite hacked news ") as directory:
        root = Path(directory)
        cases = [{"name": name, "type": 8 if name == "A Bank" else 0, "recent": recent, "seed": seed}
                 for name in GROUPS for recent in [-1, 0, 1, 2, 3, -2, 2147483647]
                 for seed in ([12345] if recent in [-1, 0, 1, 2] else [1, 2, 3, 4, 5, 6, 9])]
        cases += [{"name": "Ordinary", "type": 2, "recent": 3, "seed": 12345},
                  {"name": "Global Criminal Database", "type": 8, "recent": 0, "seed": 12345},
                  {"name": "A Bank", "type": 8, "recent": 3, "seed": 3, "action": 9, "hacker": "NPC Owner"}]
        cases += [{"name": "A Bank", "type": 8, "recent": 0, "seed": 12345, key: True}
                  for key in ["unknown", "full"]]
        write_json(root / "cases.json", cases)
        values = run(binary, data, base, root)
        assert run(binary, data, base, root, True) == values, "Tracing changed news/RNG"
        coverage = set()
        for case, value in zip(cases, values, strict=True):
            expected(case, value, coverage)
        assert coverage == {(i, j) for i in range(3) for j in range(3)}, coverage
        print(f"{len(cases)} hacked-news vectors, catalog formatting, dates, save round trips and rollback passed")
