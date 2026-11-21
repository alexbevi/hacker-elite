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


# Node order, coordinates and directed edges from GenerateLAN_Level0Cluster.
LOCK_LAYOUTS = {
    1: ([(110, 100, "hub"), (50, 200, "lock"), (150, 200, "authentication")], [(0, 1), (0, 2)], 1),
    2: ([(10, 100, "hub"), (190, 260, "lock"), (10, 240, "authentication")], [(0, 1), (1, 2), (0, 2)], 1),
    3: ([(110, 100, "hub"), (190, 200, "lock"), (110, 280, "lock"), (197, 273, "isolation-bridge"),
         (10, 200, "terminal")], [(0, 1), (1, 3), (0, 4), (4, 2), (2, 3)], 2),
    4: ([(10, 100, "hub"), (110, 100, "authentication"), (190, 100, "lock"), (10, 260, "terminal")],
        [(0, 1), (1, 2), (0, 3)], 2),
    5: ([(110, 100, "hub"), (10, 166, "terminal"), (10, 232, "terminal"), (10, 298, "terminal"),
         (170, 200, "terminal")], [(0, 1), (0, 2), (0, 3), (0, 4)], 4),
    6: ([(10, 100, "lock"), (10, 200, "isolation-bridge"), (190, 200, "lock"), (110, 260, "modem")],
        [(0, 1), (1, 2), (1, 3)], 2),
}


def expected(case, before):
    random = ConstructorRandom(before["random_state"])
    draw = random.draw
    if case.get("size", 3) >= 10:
        return dict(address="", seed=random.state)
    def placement(occupied):
        for _ in range(33):
            x, y = draw(0, 592), draw(0, 313)
            if not any(abs(x - px) <= 1 and abs(y - py) <= 1 for px, py in occupied):
                break
        return x, y

    occupied = [(h["x"], h["y"]) for h in before["hosts"]]
    x, y = placement(occupied)
    address = ".".join(map(str, reversed([draw(0, 999) for _ in range(4)])))
    choice = draw(0, 6)
    easy = ["god", "admin", "password", "love", "secure"]
    words = [b"alpha", b"beta", b"gamma"]
    if choice == 0:
        layout = [(10, 100, "hub")] + [(10 + 50 * i, 200, "terminal") for i in range(4)]
        edges = [(0, i) for i in range(1, 5)]
        output = None
    else:
        layout, edges, output = LOCK_LAYOUTS[choice]
    nodes = []
    alias = None
    for index, (nx, ny, kind) in enumerate(layout):
        node = dict(id=index, kind=kind, x=nx, y=ny, visibility=0)
        first_lock = kind == "lock" and (choice, index) in {(3, 1), (6, 0)}
        if kind == "terminal":
            node["terminal_password"] = dict(password=easy[draw(0, 4)], difficulty=75)
        if choice == 5 and index == 4:
            node["valid_subnets"] = [1, 2, 3]
        if kind == "authentication":
            node["authentication"] = dict(password=words[draw(0, 2)].decode(), difficulty=150, cypher_difficulty=180,
                                          password_level=10, cypher_level=10, locks=[output, None, None])
        if kind == "lock":
            node["lock_state"] = dict(enabled=not first_lock, auxiliary=False)
        if kind == "isolation-bridge":
            node["isolation_locks"] = [0 if choice == 6 else 1, 2]
        if kind == "modem":
            mx, my = placement(occupied + [(x, y)])
            digits = "".join(str(draw(0, 9)) for _ in range(10))[::-1]
            alias = dict(address=f"0{digits[:4]}-{digits[4:]}", x=mx, y=my,
                         lan_dial_up=dict(computer=address, node=index))
            node["modem_password"] = dict(password=words[draw(0, 2)].decode(), difficulty=200)
        difficult = kind in {"authentication", "isolation-bridge", "modem"} or (kind == "lock" and not first_lock)
        node["scan"] = dict(threshold=draw(0, 1023), difficulty=2 if difficult else 1)
        nodes.append(node)
    for _ in edges:
        draw(0, 1023)
    if output is None:
        output = draw(1, 4)
    router = len(nodes)
    nodes.append(dict(id=router, kind="router", x=nodes[0]["x"] - 70, y=0,
                      visibility=2, scan=dict(threshold=draw(0, 1023), difficulty=1)))
    draw(0, 1023)
    main_password = easy[draw(0, 4)]
    main = len(nodes)
    nodes.append(dict(id=main, kind="main-server", x=nodes[output]["x"] + 70, y=nodes[output]["y"] + 120,
                      visibility=0, scan=dict(threshold=draw(0, 1023), difficulty=1)))
    draw(0, 1023)
    rotation = draw(0, 3)
    for node in nodes:
        dx, dy = node["x"] - 110, node["y"] - 200
        rx, ry = [(dx, dy), (-dy, dx), (-dx, -dy), (dy, -dx)][rotation]
        node.update(x=110 + rx, y=200 + ry)

    links = [dict(**{"from": a}, to=b, visibility=0, probe=dict(threshold=draw(0, 1023), difficulty=1))
             for a, b in [*edges, (router, 0), (output, main)]]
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
    if alias:
        locations.append(alias["address"])
    sources = [locations[draw(0, len(locations) - 1)] for _ in range(draw(0, 9))]
    draw(0, 2)
    admin = bytearray(words[draw(0, 2)].ljust(8, b"\0"))
    for _ in range(draw(0, 4)):
        index = draw(0, 7)
        admin[index] = 97 + draw(0, 25)
    return dict(address=address, x=x, y=y, seed=random.state, topology=dict(nodes=nodes, links=links), choice=choice,
                rotation=rotation, output=output, main_password=main_password, capacity=capacity, files=files,
                sources=sources, alias=alias, admin=bytes(admin).split(b"\0", 1)[0].decode())


def verify(case, item):
    before, actual = item["before"], item["actual"]
    provider = case.get("provider")
    if case.get("reject"):
        assert actual.get("error"), (case, actual)
        if case.get("cancelled"):
            assert actual["failure"] == 4
        return None
    after = actual["after"]
    if provider in {"custom", "custom-locks", "custom-dial-up"}:
        assert actual["address"] == "77.8.9.10"
        assert actual["reads"] == actual["masks"] == 0 and after["random_state"] == before["random_state"]
        nodes = after["company_world"]["computers"][-1]["lan_topology"]["nodes"]
        if provider == "custom-locks":
            assert [node["kind"] for node in nodes] == ["router", "authentication", "lock"]
            assert nodes[1]["authentication"] == dict(password="custom-gate", difficulty=150, cypher_difficulty=180,
                                                      password_level=2, cypher_level=4, locks=[None, None, 2])
            assert nodes[2]["lock_state"] == dict(enabled=False, auxiliary=True)
        elif provider == "custom-dial-up":
            assert [node["kind"] for node in nodes] == ["router", "modem"]
            assert nodes[1]["modem_password"] == dict(password="custom-modem", difficulty=200)
            assert after["hosts"][-1]["lan_dial_up"] == dict(computer=actual["address"], node=1)
        else:
            assert [node["kind"] for node in nodes] == ["router"]
        return None
    want = expected(case, before)
    assert actual["address"] == want["address"] and after["random_state"] == want["seed"], (case, actual["address"], want)
    assert actual["masks"] == (0 if case.get("size", 3) >= 10 else 1)
    assert actual["reads"] == bool(want["address"])
    if not want["address"]:
        assert dict(after, random_state=before["random_state"]) == before
        return want

    host = after["hosts"][len(before["hosts"])]
    computer = after["company_world"]["computers"][-1]
    if want["alias"]:
        alias = after["hosts"][-1]
        assert {key: alias[key] for key in want["alias"]} == want["alias"]
        assert alias["files"] is None and not alias["targetable"] and not alias["listed"]
        assert alias["name"] == host["name"] and alias["owner"] == host["owner"]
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
    auth = '''host.lan_node("77.8.9.10", "authentication", 20, 30, 0, 71, 2, "")
        host.lan_node("77.8.9.10", "lock", 30, 40, 0, 72, 2, "")
        host.lan_lock_state("77.8.9.10", 2, false, true)
    '''
    modem = 'host.lan_node("77.8.9.10", "modem", 30, 40, 0, 62, 2, "custom-modem")\n'
    dial_up = 'host.lan_dial_up("77.8.9.10", 1, "09876-543210", 20, 25)\n'
    returned = 'return "77.8.9.10"'
    for name, body in {
        "custom": computer + router + returned,
        "custom-dial-up": computer + router + modem + dial_up + returned,
        "no-dial-up": computer + router + modem + returned,
        "duplicate-dial-up": computer + router + modem + dial_up + dial_up + returned,
        "bad-dial-up-node": computer + router + dial_up.replace('", 1,', '", 0,') + returned,
        "custom-locks": computer + router + auth +
        'host.lan_authentication("77.8.9.10", 1, "custom-gate", 2, 4, -1, -1, 2); return "77.8.9.10"',
        "bad-lock-slot": computer + router + auth +
        'host.lan_authentication("77.8.9.10", 1, "custom-gate", 2, 4, 0, -1, -1); return "77.8.9.10"',
        "no-auth-state": computer + router + auth + 'return "77.8.9.10"',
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
        cases = [dict(seed=seed) for seed in range(1, 121)]
        # Save a subnet-restricted layout for inspection in a fresh process.
        for case in cases:
            random = ConstructorRandom(case["seed"])
            for _ in range(2):
                random.draw(0, 592)
            for _ in range(4):
                random.draw(0, 999)
            if random.draw(0, 6) == 5:
                case["save"] = True
                break
        cases.extend(dict(size=size, missing_mask=True) for size in [10, 20, 30, 40, 41, 2**31 - 1])
        cases.extend(dict(provider=name, missing_mask=True) for name in ["custom", "custom-locks", "custom-dial-up"])
        cases.append(dict(reject=True, cancelled=True))
        cases.extend(dict(provider=name, reject=True)
                     for name in ["error", "partial", "existing", "bad-link", "bad-lock-slot", "no-auth-state",
                                  "no-dial-up", "duplicate-dial-up", "bad-dial-up-node"])
        write_json(root / "cases.json", cases)
        result = subprocess.run([str(binary), str(data), str(base), str(root), "--lan"],
                                text=True, capture_output=True, timeout=240)
        assert result.returncode == 0, result.stderr
        observed = json.loads((root / "observed.json").read_text())
        modeled = [verify(case, item) for case, item in zip(cases, observed, strict=True)]
        generated = [vector for vector in modeled if vector and vector["address"]]
        assert {(v["choice"], v["rotation"]) for v in generated} == {
            (choice, rotation) for choice in [0, *LOCK_LAYOUTS] for rotation in range(4)}
        assert {v["output"] for v in generated if v["choice"] == 0} == set(range(1, 5))
        save = next(item["actual"]["after"] for case, item in zip(cases, observed, strict=True) if case.get("save"))
        assert save["company_world"]["computers"][-1]["layout"] == "lan-router"
        assert [node["kind"] for node in save["company_world"]["computers"][-1]["lan_topology"]["nodes"]] == [
            "hub", "terminal", "terminal", "terminal", "terminal", "router", "main-server"]
        assert save["company_world"]["computers"][-1]["lan_topology"]["nodes"][4]["valid_subnets"] == [1, 2, 3]
        restored = subprocess.run([str(binary), str(data), str(base), str(root), "--lan-inspect"],
                                  text=True, capture_output=True, timeout=30)
        assert restored.returncode == 0, restored.stderr
        assert json.loads((root / "restored.json").read_text()) == save
        print(f"{len(cases)} LAN layouts, ordered draws, provider rollback and saved inspection passed")
