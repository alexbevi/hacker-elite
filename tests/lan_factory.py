# SPDX-License-Identifier: GPL-3.0-or-later
"""Native LAN layout draws, candidate isolation and fresh-process inspection."""
import copy
import json
from pathlib import Path
import subprocess
import sys
import tempfile

from catalog_fixture import write_json
from fixtures.internal_services import ConstructorRandom
from gameplay_pack_fixture import gameplay_pack


def expected(case, before):
    random = ConstructorRandom(before["random_state"])
    draw = random.draw
    if case.get("size", 3) >= 10:
        return dict(address="", seed=random.state)
    for _ in range(33):
        x, y = draw(0, 592), draw(0, 313)
        if not any(abs(x - h["x"]) <= 1 and abs(y - h["y"]) <= 1 for h in before["hosts"]):
            break
    address = ".".join(map(str, reversed([draw(0, 999) for _ in range(4)])))
    choice = draw(0, 6)
    if choice:
        return dict(address="", choice=choice, seed=random.state)

    easy = ["god", "admin", "password", "love", "secure"]
    nodes = [dict(id=0, kind="hub", x=10, y=100, visibility=0, threshold=draw(0, 1023))]
    for terminal in range(1, 5):
        password = easy[draw(0, 4)]
        nodes.append(dict(id=terminal, kind="terminal", x=50 * (terminal - 1) + 10, y=200,
                          visibility=0, threshold=draw(0, 1023),
                          terminal_password=dict(password=password, difficulty=75)))
    for _ in range(4):
        draw(0, 1023)
    terminal = draw(1, 4)
    nodes.append(dict(id=5, kind="router", x=-60, y=0, visibility=2, threshold=draw(0, 1023)))
    draw(0, 1023)
    main_password = easy[draw(0, 4)]
    nodes.append(dict(id=6, kind="main-server", x=nodes[terminal]["x"] + 70, y=320,
                      visibility=0, threshold=draw(0, 1023)))
    draw(0, 1023)
    rotation = draw(0, 3)
    for node in nodes:
        dx, dy = node["x"] - 110, node["y"] - 200
        rx, ry = [(dx, dy), (-dy, dx), (-dx, -dy), (dy, -dx)][rotation]
        node.update(x=110 + rx, y=200 + ry, scan=dict(threshold=node.pop("threshold"), difficulty=1))

    edges = [(0, 1), (0, 2), (0, 3), (0, 4), (5, 0), (terminal, 6)]
    links = [dict(**{"from": a}, to=b, visibility=0, probe=dict(threshold=draw(0, 1023), difficulty=1))
             for a, b in edges]
    capacity = int(random.normal(100, 40))
    used, files = 0, []
    for _ in range(int(random.normal(10, 5))):
        kind = draw(1, 2)
        size = int(random.normal(6, 4))
        encryption, compression = draw(0, 1), draw(0, 1)
        title = f"Fix-{'data' if kind == 1 else 'prog'}-{draw(0, 99998)}"
        if compression:
            compression = draw(0, 4)
        if encryption:
            encryption = draw(0, 4)
        if used + size <= capacity:
            files.append(dict(title=title, type=kind, size=size, encrypted=encryption,
                              compressed=compression, version=1.0, software_type=0))
            used += size
    locations = [host["address"] for host in before["hosts"]] + [address]
    sources = [locations[draw(0, len(locations) - 1)] for _ in range(draw(0, 9))]
    words = [b"alpha", b"beta", b"gamma"]
    draw(0, 2)
    admin = bytearray(words[draw(0, 2)].ljust(8, b"\0"))
    for _ in range(draw(0, 4)):
        index = draw(0, 7)
        admin[index] = 97 + draw(0, 25)
    return dict(address=address, x=x, y=y, seed=random.state, topology=dict(nodes=nodes, links=links),
                rotation=rotation, terminal=terminal, main_password=main_password, capacity=capacity, files=files,
                sources=sources, admin=bytes(admin).split(b"\0", 1)[0].decode())


def verify(case, item):
    before, actual = item["before"], item["actual"]
    provider = case.get("provider")
    if case.get("reject"):
        assert actual.get("error"), (case, actual)
        if case.get("cancelled"):
            assert actual["failure"] == 4
        return None
    after = actual["after"]
    if provider == "custom":
        assert actual["address"] == "77.8.9.10"
        assert actual["reads"] == actual["masks"] == 0 and after["random_state"] == before["random_state"]
        assert [node["kind"] for node in after["company_world"]["computers"][-1]["lan_topology"]["nodes"]] == ["router"]
        return None
    want = expected(case, before)
    assert actual["address"] == want["address"] and after["random_state"] == want["seed"], (case, actual["address"], want)
    assert actual["masks"] == (0 if case.get("size", 3) >= 10 else 1)
    assert actual["reads"] == bool(want["address"])
    if not want["address"]:
        assert dict(after, random_state=before["random_state"]) == before
        return want

    host, computer = after["hosts"][-1], after["company_world"]["computers"][-1]
    assert host["address"] == computer["address"] == want["address"]
    assert (host["x"], host["y"], host["listed"], host["targetable"]) == (want["x"], want["y"], False, True)
    assert computer["layout"] == "lan-router" and computer["lan_topology"] == want["topology"], (case, want["topology"])
    assert computer["running"] and computer["externally_open"] and computer["revelation_version"] == 0.0
    assert computer["security"] == dict(type=64, speed=5, action=9, systems=[
        dict(type=1, level=5, enabled=True), dict(type=4, level=5, enabled=True)])
    assert computer["password_challenge"] == dict(password=want["main_password"], difficulty=500)
    assert computer["high_security"] == [dict(kind="password", security=10), dict(kind="voice", security=10)]
    assert computer["records"]["entries"][0]["fields"] == dict(Name="admin", Password=want["admin"], Security="1")
    assert len(host["files"]["memory"]) == want["capacity"]
    assert [item["data"] for item in host["files"]["entries"]] == want["files"]
    for pair, source in zip(computer["logs"], want["sources"], strict=True):
        assert pair["visible"] == pair["original"] == dict(date=before["date"], source=source, owner=" ",
            type=1, suspicious=0, data=["Accessed File", None, None])
    return want


def write_packs(root, base):
    model = json.loads((base / "manifest.json").read_text())
    computer = '''host.computer("77.8.9.10", company .. " Local Area Network", company,
        "org.hackerelite.base:world.computer.lan", "org.hackerelite.base:world.company.name",
        10, 20, false, 1, true, 64, 5, 9, 0, true, true)
        host.bank("77.8.9.10", 10)
        host.lan("77.8.9.10")
    '''
    router = 'host.lan_node("77.8.9.10", "router", 10, 20, 2, 42, 1, "")\n'
    for name, body in {
        "custom": computer + router + 'return "77.8.9.10"',
        "error": computer + router + 'error("internal-factory-private")',
        "partial": computer + router + 'return ""',
        "existing": 'return "10.20.30.41"',
        "bad-link": computer + router + 'host.lan_link("77.8.9.10", 0, 1, 3, 3, 1); return "77.8.9.10"',
    }.items():
        folder = root / name
        manifest = gameplay_pack(folder)
        manifest["id"] = "org.example.lan"
        manifest["requires"] += ["lan-factory-v1"]
        manifest["dependencies"] = {"org.hackerelite.base": model["version"]}
        declaration = copy.deepcopy(model["behaviors"]["world.lan"])
        declaration["script"] = "scripts/flow.lua"
        manifest["behaviors"] = {"factory": declaration}
        manifest["replacements"] = {"org.hackerelite.base:world.lan": "factory"}
        write_json(folder / "manifest.json", manifest)
        (folder / "scripts/flow.lua").write_text("return {lan_computer=function(company) " + body + " end}")


if __name__ == "__main__":
    binary, data, base = [Path(arg).resolve() for arg in sys.argv[1:4]]
    with tempfile.TemporaryDirectory(prefix="he generated lan ") as directory:
        root = Path(directory)
        write_packs(root, base)
        cases = [dict(seed=seed) for seed in range(1, 90)]
        # Find a successful initial layout for the saved inspection without retrying inside the factory.
        for case in cases:
            random = ConstructorRandom(case["seed"])
            for _ in range(2):
                random.draw(0, 592)
            for _ in range(4):
                random.draw(0, 999)
            if random.draw(0, 6) == 0:
                case["save"] = True
                break
        cases.extend(dict(size=size, missing_mask=True) for size in [10, 20, 30, 40, 41, 2**31 - 1])
        cases.extend([dict(provider="custom", missing_mask=True), dict(reject=True, cancelled=True)])
        cases.extend(dict(provider=name, reject=True) for name in ["error", "partial", "existing", "bad-link"])
        write_json(root / "cases.json", cases)
        result = subprocess.run([str(binary), str(data), str(base), str(root), "--lan"],
                                text=True, capture_output=True, timeout=240)
        assert result.returncode == 0, result.stderr
        observed = json.loads((root / "observed.json").read_text())
        modeled = [verify(case, item) for case, item in zip(cases, observed, strict=True)]
        assert {vector["choice"] for vector in modeled if vector and "choice" in vector} == set(range(1, 7))
        assert {vector["rotation"] for vector in modeled if vector and vector["address"]} == set(range(4))
        assert {vector["terminal"] for vector in modeled if vector and vector["address"]} == set(range(1, 5))
        save = next(item["actual"]["after"] for case, item in zip(cases, observed, strict=True) if case.get("save"))
        assert save["company_world"]["computers"][-1]["layout"] == "lan-router"
        restored = subprocess.run([str(binary), str(data), str(base), str(root), "--lan-inspect"],
                                  text=True, capture_output=True, timeout=30)
        assert restored.returncode == 0, restored.stderr
        assert json.loads((root / "restored.json").read_text()) == save
        print(f"{len(cases)} LAN layouts, ordered draws, provider rollback and saved inspection passed")
