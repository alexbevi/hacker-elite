# SPDX-License-Identifier: GPL-3.0-or-later
"""Earn framing claims through NPC attribution and replay each saved stage."""
import argparse
import json
import tempfile
from gameplay_pack_fixture import behavior_script
from functools import partial
from pathlib import Path

from account_change_journey import difference
from remove_computer_generation import pack
from remove_user_journey import run as run_journey
from trace_user_journey import fixtures as investigation_fixtures
from tiff_probe import tiff

run = partial(run_journey, private_text="frame-journey-private-key")


def fixtures(root, base):
    investigation_fixtures(root, base)
    for name, color in [("accessdenied", [140, 0, 0]), ("accessgranted", [0, 140, 0])]:
        (root / f"graphics/{name}.tif").write_bytes(tiff(100, 20, 3, bytes(color) * 2000))
    generation = behavior_script(base, "missions.generate").read_text()
    manifest = json.loads((base / "manifest.json").read_text())
    feature, = (item for item in manifest["requires"] if item.startswith("mission-generation-v"))
    first = generation.index("local function frame_user(")
    last = generation.index("\nlocal function attempts(", first)
    family = generation[first:last]
    quote = "    local quoted = payment < 0 and -((-payment) // 100) * 100 or (payment // 100) * 100"
    assert family.count(quote) == 1
    generation = generation[:first] + family.replace(quote, "    local quoted = 777") + generation[last:]
    modifier = behavior_script(base, "tasks.log-modifier").read_text()
    assert modifier.count("return 50") == 1
    pack(root, base, "frame-journey-custom", [
        ("missions.generate", feature, generation),
        ("tasks.log-modifier", "log-modifier-v1", modifier.replace("return 50", "return 2")),
    ])


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("binary", type=Path)
    parser.add_argument("data", type=Path)
    parser.add_argument("base", type=Path)
    parser.add_argument("--crime", choices=["hacking", "destruction", "financial"], default="hacking")
    parser.add_argument("--scenario", choices=["default", "custom"])
    parser.add_argument("--play-only", action="store_true")
    args = parser.parse_args()
    binary, data, base = (path.resolve() for path in [args.binary, args.data, args.base])
    with tempfile.TemporaryDirectory(prefix="he framing journey ") as directory:
        root = Path(directory)
        fixtures(root, base)
        for variant in [args.scenario] if args.scenario else ["default", "custom"]:
            scenario = f"frame-{args.crime}-{variant}"
            expected = run(binary, data, base, root, scenario, "journey")
            if not args.play_only:
                modes = ["edited", "arrest-pending", "queued", "paid"]
                if args.crime == "destruction":
                    modes.insert(2, "wrong-crime")
                if args.crime == "financial":
                    modes.insert(1, "corroborated")
                for mode in modes:
                    restored = run(binary, data, base, root, scenario, mode)
                    assert expected == restored, (scenario, mode, difference(expected, restored))
