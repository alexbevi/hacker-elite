# SPDX-License-Identifier: GPL-3.0-or-later
"""Compare live bounce/deletion/investigation journeys and saved continuation."""
import copy
import json
import re
import subprocess
import sys
import tempfile
from pathlib import Path

from catalog_fixture import write_json
from desktop_world import fixtures as desktop_fixtures
from gameplay_pack_fixture import behavior_script, gameplay_pack
from tiff_probe import tiff


def fixtures(root, base):
    desktop_fixtures(root, base)
    (root / "graphics/software/log.tif").write_bytes(tiff(20, 15, 3, bytes([80, 160, 30]) * 20 * 15))
    model = json.loads((base / "manifest.json").read_text())
    directory = root / "custom"
    pack = gameplay_pack(directory)
    pack["id"] = "org.example.trace-recovery"
    pack["dependencies"] = {"hacker-elite": model["version"]}
    pack["requires"].append("log-trace-v2")
    declaration = copy.deepcopy(model["behaviors"]["world.log-trace"])
    pack["behaviors"] = {"trace": declaration}
    pack["replacements"] = {"hacker-elite:world.log-trace": "trace"}
    source = (base / declaration["script"]).read_text()
    assert "if skill > 6 then" in source
    declaration["script"] = "scripts/flow.lua"
    (directory / declaration["script"]).write_text(source.replace("if skill > 6 then", "if skill > 100 then"))

    write_json(directory / "manifest.json", pack)

    dispatch = behavior_script(base, "missions.npc-dispatch").read_text()
    selected = """local m=(function() %s end)()
m.choose_agent=function()return 1 end
m.choose_mission=function(now,notified)
    host.assign(0);host.attempt(notified+3600);return nil
end
return m""" % dispatch
    for name, script in [("uptake", selected),
                         ("uptake-retired", 'error("npc-uptake-journey-private-provider")')]:
        folder = root / name
        pack = gameplay_pack(folder)
        pack["id"] = "org.example.trace-" + name
        pack["dependencies"] = {"hacker-elite": model["version"]}
        pack["requires"].append("npc-mission-dispatch-v3")
        declaration = copy.deepcopy(model["behaviors"]["missions.npc-dispatch"])
        declaration["script"] = "scripts/dispatch.lua"
        pack["behaviors"] = {"dispatch": declaration}
        pack["replacements"] = {"hacker-elite:missions.npc-dispatch": "dispatch"}
        write_json(folder / "manifest.json", pack)
        (folder / declaration["script"]).write_text(script)


if __name__ == "__main__":
    binary, data, base = [Path(value).resolve() for value in sys.argv[1:4]]
    scenarios = ["default-v1", "default-v4", "custom-v1", "custom-v4", "uptake-v1"]
    if "--scenario" in sys.argv:
        scenarios = [sys.argv[sys.argv.index("--scenario") + 1]]
    with tempfile.TemporaryDirectory(prefix="he tracing journey é ") as directory:
        root = Path(directory)
        outputs = []
        for logging in [False, True]:
            folder = root / ("on" if logging else "off")
            folder.mkdir()
            fixtures(folder, base)
            results = {}
            for scenario in scenarios:
                diagnostics = ""
                modes = ["play"] if "--play-only" in sys.argv else ["play", "first", "second"]
                for mode in modes:
                    home = folder / (scenario + "-" + mode)
                    stored = {p.name: (p.read_bytes(), p.stat().st_mtime_ns) for p in home.iterdir() if p.is_file()} if mode != "play" else {}
                    command = list(map(str, [binary, folder, data, base, Path(__file__).parent / "fixtures/calendar-fallback.ttf", scenario, mode]))
                    if logging:
                        command.append("--logging")
                    result = subprocess.run(command, capture_output=True, text=True, timeout=150)
                    print(result.stdout, end="", flush=True)
                    assert result.returncode == 0, (scenario, mode, result.stderr)
                    if mode == "second":
                        assert stored == {p.name: (p.read_bytes(), p.stat().st_mtime_ns) for p in home.iterdir() if p.is_file()}, "Restart wrote profile storage"
                    for private in ["trace-journey-private-key", "ordinary-private-key",
                                    "npc-uptake-journey-private-provider", "Saved owner", "Other owner",
                                    "PLAYER", "CODE:'", "NAME:'"]:
                        assert private not in result.stderr, (private, result.stderr)
                    if logging:
                        assert "NPC attempt committed" in result.stderr
                        assert "NPC trace lookup" in result.stderr and "NPC trace hop" in result.stderr
                        if mode == "play":
                            assert "Active trace started" in result.stderr and "Active trace advanced" in result.stderr
                            assert result.stderr.count("Log deletion finished") == 1
                            assert "Investigation admission committed target=trace-target" in result.stderr
                            assert "NPC uptake committed" in result.stderr
                            order = [result.stderr.index(value) for value in [
                                "Log deletion finished", "Investigation admission committed target=trace-target",
                                "NPC uptake committed", "NPC trace lookup", "NPC attempt committed",
                            ]]
                            assert order == sorted(order), "Committed diagnostics changed event order"
                        assert "Active trace caught" not in result.stderr
                        provider = "org.example.trace-recovery:trace" if scenario.startswith("custom") else "hacker-elite:world.log-trace"
                        assert "provider=" + provider in result.stderr
                        if scenario == "default-v1":
                            assert "op=recover" in result.stderr or "hop recovery" in result.stderr
                            assert "outcome=caught" in result.stderr and "stop=origin" in result.stderr
                        else:
                            assert "outcome=exhausted" in result.stderr and "stop=missing" in result.stderr
                        diagnostics += result.stderr
                    else:
                        assert not result.stderr, result.stderr
                    value = json.loads((folder / (scenario + "-" + mode + ".json")).read_text())
                    if mode == "play":
                        results[scenario] = value
                    else:
                        assert value == results[scenario], (scenario, mode, "Saved continuation differs")
                if logging:
                    assert re.search(r"NPC trace hop .*bank=trace-relay .*slot=", diagnostics)
            outputs.append(results)
        assert outputs[0] == outputs[1], "Logging changed world/RNG/schedule/UI outcomes"
    print("Live tracing journeys agree across logging modes and saved boundaries")
