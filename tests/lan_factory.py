# SPDX-License-Identifier: GPL-3.0-or-later
"""LAN layout draws, candidate isolation and fresh-process inspection."""
import copy
import json
from pathlib import Path
import subprocess
import sys
import tempfile

from catalog_fixture import write_json
from fixtures.internal_services import ConstructorRandom
from fixtures.name_index import preorder
from gameplay_pack_fixture import gameplay_pack


# Node order, coordinates and directed edges from GenerateLAN_Level0Cluster.
LOCK_LAYOUTS = {
    0: ([(10, 100, "hub"), *((10 + 50 * i, 200, "terminal") for i in range(4))],
        [(0, i) for i in range(1, 5)], None),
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
LEVEL_ONE_LAYOUTS = {
    0: ([(146, 100, "hub"), (10, 236, "hub"), (146, 315, "authentication"), (265, 315, "lock"),
         (146, 166, "terminal"), (146, 216, "terminal"), (146, 266, "terminal")],
        [(0, 1), (1, 2), (0, 3), (3, 2), (1, 4), (1, 5), (1, 6)], 3),
    1: ([(146, 100, "hub"), (10, 236, "lock"), (146, 236, "authentication"), (265, 335, "lock"),
         (146, 335, "isolation-bridge")], [(0, 1), (0, 2), (1, 4), (0, 3), (3, 4)], 3),
    2: ([(10, 168, "hub"), (78, 168, "authentication"), (146, 168, "lock"), (214, 168, "terminal"),
         (146, 100, "terminal"), (146, 236, "authentication"), (146, 304, "lock"), (78, 304, "terminal")],
        [(0, 1), (1, 2), (2, 3), (2, 4), (2, 5), (5, 6), (6, 7)], 6),
    # Original radio puzzles in default choices 3 and 4.
    3: ([(20, 100, "hub"), (108, 100, "terminal"), (108, 188, "authentication"), (108, 276, "lock"),
         (196, 276, "hub"), (196, 100, "radio-transmitter"), (196, 364, "terminal"),
         (20, 364, "radio-receiver"), (284, 188, "radio-receiver")],
        [(0, 1), (1, 2), (2, 3), (3, 4), (4, 5), (4, 6)], 8),
    4: ([(28, 110, "hub"), (28, 202, "radio-transmitter"), (120, 110, "terminal"),
         (120, 202, "radio-receiver"), (212, 202, "hub"), (212, 110, "authentication"), (212, 294, "lock"),
         (120, 294, "terminal"), (304, 294, "terminal"), (304, 202, "radio-transmitter"), (396, 110, "radio-receiver")],
        [(0, 1), (0, 2), (3, 4), (4, 5), (4, 6), (6, 7), (6, 8), (4, 9)], 10),
    5: ([(10, 100, "hub"), (10, 304, "terminal"), (146, 100, "authentication"), (146, 236, "lock"),
         (146, 304, "terminal"), (214, 100, "modem")], [(0, 1), (0, 2), (0, 3), (3, 4)], 5),
}
LEVEL_ONE_AUTH_LOCKS = {0: {2: 3}, 1: {2: 1}, 2: {1: 2, 5: 6}, 3: {2: 3}, 4: {5: 6}, 5: {2: 3}}
LEVEL_ONE_DIFFICULTIES = {
    0: (1, 1, 2, 2, 1, 1, 1), 1: (1, 1, 2, 1, 2), 2: (1, 1, 1, 1, 1, 2, 2, 2),
    3: (1, 1, 2, 2, 2, 2, 1, 2, 3), 4: (1, 1, 1, 2, 2, 2, 2, 2, 3, 2, 3), 5: (1, 1, 2, 2, 2, 3),
}
LEVEL_ONE_ALLOWED_SUBNETS = {(0, 2): [4, 5, 6], (2, 5): [3], (5, 2): [1]}
# Grid coordinates and scan strengths for the original upper-tier layouts.
UPPER_LAYOUTS = {
    0: ([(0, 0, "hub", 1), (0, 1, "authentication", 2), (0, 2, "lock", 2), (1, 2, "hub", 2),
         (1, 3, "authentication", 3), (2, 2, "lock", 3), (3, 2, "hub", 2), (3, 3, "lock", 2),
         (4, 2, "isolation-bridge", 3), (4, 3, "lock", 3), (3, 4, "hub", 3), (4, 4, "main-server", 3),
         (2, 0, "terminal", 1)],
        [(0, 1), (1, 2), (2, 3), (3, 4), (3, 5), (5, 6), (6, 7), (6, 8), (7, 8),
         (8, 9), (9, 10), (10, 11), (0, 12)], 11),
    1: ([(0, 0, "hub", 1), (1, 0, "terminal", 1), (0, 1, "authentication", 2), (0, 2, "lock", 2),
         (1, 2, "hub", 2), (1, 3, "authentication", 3), (2, 2, "terminal", 2), (3, 3, "hub", 2),
         (4, 3, "lock", 3), (3, 1, "modem", 3), (4, 4, "main-server", 3), (2, 4, "terminal", 3)],
        [(0, 1), (0, 2), (2, 3), (3, 4), (4, 5), (4, 6), (6, 11), (9, 7), (7, 8), (8, 10)], 10),
    2: ([(1, 0, "hub", 1), (0, 0, "terminal", 2), (2, 0, "radio-transmitter", 2),
         (0, 2, "radio-receiver", 1), (0, 3, "authentication", 2), (0, 4, "lock", 3),
         (2, 2, "radio-receiver", 1), (2, 3, "authentication", 3), (2, 4, "lock", 3),
         (4, 2, "radio-receiver", 1), (4, 3, "authentication", 3), (4, 4, "lock", 3),
         (4, 0, "main-server", 1), (3, 0, "hub", 2)],
        [(0, 1), (0, 2), (0, 13), (13, 12), (3, 4), (4, 5), (6, 7), (7, 8), (9, 10), (10, 11)], 12),
    3: ([(0, 0, "hub", 1), (1, 0, "terminal", 1), (0, 1, "authentication", 2), (0, 2, "lock", 3),
         (1, 2, "hub", 2), (1, 3, "authentication", 3), (2, 2, "lock", 3), (3, 2, "terminal", 3),
         (3, 1, "radio-transmitter", 3), (4, 3, "radio-receiver", 3), (3, 4, "hub", 2),
         (4, 4, "lock", 3), (2, 4, "authentication", 3), (4, 5, "main-server", 3)],
        [(0, 1), (0, 2), (0, 3), (3, 4), (4, 5), (4, 6), (6, 7), (6, 8), (9, 10), (10, 11), (10, 12), (11, 13)], 13),
}
UPPER_AUTH_LOCKS = {0: {1: 2, 4: 5}, 1: {2: 3, 5: 8}, 2: {4: 5, 7: 8, 10: 11}, 3: {2: 3, 5: 6, 12: 11}}


def expected(case, before):
    random = ConstructorRandom(before["random_state"])
    draw = random.draw
    level = min(case.get("size", 3) // 10, 4)
    def placement(occupied):
        for _ in range(33):
            x, y = draw(0, 592), draw(0, 313)
            if not any(abs(x - px) <= 1 and abs(y - py) <= 1 for px, py in occupied):
                break
        return x, y

    occupied = [(h["x"], h["y"]) for h in before["hosts"]]
    x, y = placement(occupied)
    address = ".".join(map(str, reversed([draw(0, 999) for _ in range(4)])))
    choice = draw(0, (6, 5, 3, 3, 3)[level])
    easy = ["god", "admin", "password", "love", "secure"]
    words = [word.encode() for word in case.get("words", ["alpha", "beta", "gamma"])]
    def complex_password():
        assert len(random.password_word(words)) <= 8
        password = bytearray(random.password_word(words).ljust(8, b"\0"))
        for _ in range(draw(0, 4)):
            index = draw(0, 7)
            password[index] = 97 + draw(0, 25)
        return bytes(password).split(b"\0", 1)[0].decode()
    def password(strength):
        if strength == 1:
            return easy[draw(0, 4)]
        if strength == 2:
            return random.password_word(words).decode()
        return complex_password()
    nodes, aliases = [], []
    main_password = None

    def section(level, choice, layout, edges, output, origin=(0, 100), turns=0, grid=None):
        nonlocal main_password
        first = len(nodes)
        local_nodes = []
        for index, (nx, ny, kind) in enumerate(layout):
            node = dict(id=index, kind=kind, x=nx, y=ny, visibility=0)
            open_lock = (level >= 3 and choice == 0 and index == 7) or (level, choice, index) in {(0, 3, 1), (0, 6, 0)}
            difficulty = (grid[index][3] if level >= 3 else
                          LEVEL_ONE_DIFFICULTIES[choice][index] if level == 1 else
                          2 if kind in {"authentication", "isolation-bridge", "modem"} or (kind == "lock" and not open_lock)
                          else 1)
            if level == 1 and (choice, index) in LEVEL_ONE_ALLOWED_SUBNETS:
                node["valid_subnets"] = LEVEL_ONE_ALLOWED_SUBNETS[choice, index]
            if kind == "terminal":
                node["terminal_password"] = dict(password=password(difficulty), difficulty=75)
                if level == 1 and choice == 5 and index == 4:
                    node["terminal_dial_up"] = 5
                if level >= 3 and choice == 1 and index == 1:
                    node["terminal_dial_up"] = 9
            if level == 0 and choice == 5 and index == 4:
                node["valid_subnets"] = [1, 2, 3]
            if kind == "authentication":
                target = (UPPER_AUTH_LOCKS[choice][index] if level >= 3 else
                          LEVEL_ONE_AUTH_LOCKS[choice][index] if level == 1 else output)
                node["authentication"] = dict(password=password(difficulty), difficulty=150, cypher_difficulty=180,
                                              password_level=10, cypher_level=10, locks=[target, None, None])
                if level >= 3 and (choice, index) in {(1, 5), (3, 2)}:
                    node["valid_subnets"] = [6] if choice == 1 else [1]
            if kind == "lock":
                node["lock_state"] = dict(enabled=not open_lock, auxiliary=False)
            if kind == "isolation-bridge":
                node["isolation_locks"] = ([7, 9] if level >= 3 else
                                           [1, 3] if level == 1 else [0 if choice == 6 else 1, 2])
            if kind == "modem":
                mx, my = placement([*occupied, (x, y), *((alias["x"], alias["y"]) for alias in aliases)])
                digits = "".join(str(draw(0, 9)) for _ in range(10))[::-1]
                alias = dict(address=f"0{digits[:4]}-{digits[4:]}", x=mx, y=my,
                             lan_dial_up=dict(computer=address, node=first + index))
                aliases.append(alias)
                node["modem_password"] = dict(password=password(difficulty), difficulty=200)
            if kind == "main-server":
                main_password = password(difficulty)
            node["scan"] = dict(threshold=draw(0, 1023), difficulty=difficulty)
            local_nodes.append(node)
        if level == 1 and choice in {3, 4}:
            previous_channel = None
            for receiver in [node for node in local_nodes if node["kind"] == "radio-receiver"]:
                ghz = 140 + draw(0, 39)
                while ghz == previous_channel:
                    ghz = 140 + draw(0, 39)
                previous_channel = ghz
                receiver["receiver_frequency"] = ghz * 10 + draw(0, 9)
            if choice == 3:
                local_nodes[1]["terminal_radio"] = 8
            else:
                local_nodes[2]["terminal_radio"] = 3
                local_nodes[7 + draw(0, 1)]["terminal_radio"] = 10
        if level >= 3 and choice in {2, 3}:
            receiver_ids = [3, 6, 9] if choice == 2 else [9]
            reserved = set()
            for receiver in receiver_ids:
                ghz = 140 + draw(0, 39)
                while ghz in reserved:
                    ghz = 140 + draw(0, 39)
                reserved.add(ghz)
                local_nodes[receiver]["receiver_frequency"] = ghz * 10 + draw(0, 9)
            if choice == 2:
                local_nodes[1]["terminal_radios"] = receiver_ids
            else:
                local_nodes[7]["terminal_radio"] = 9
        for _ in edges:
            draw(0, 1023)
        if output is None:
            output = draw(1, 4)
        for node in local_nodes:
            dx, dy = node["x"] - 110, node["y"] - 200
            rx, ry = [(dx, dy), (-dy, dx), (-dx, -dy), (dy, -dx)][turns]
            node.update(id=first + node["id"], x=origin[0] + 110 + rx, y=origin[1] + 100 + ry)
            for key in ("terminal_radio", "terminal_dial_up"):
                if key in node:
                    node[key] += first
            for key in ("valid_subnets", "isolation_locks", "terminal_radios"):
                if key in node:
                    node[key] = [first + id for id in node[key]]
            if "authentication" in node:
                auth = node["authentication"]
                auth["locks"] = [None if id is None else first + id for id in auth["locks"]]
            if level >= 3 and choice == 2 and node["kind"] == "main-server":
                node["main_server_guards"] = [5, 8, 11]
        nodes.extend(local_nodes)
        return first, first + output, [(first + a, first + b) for a, b in edges]

    def junction(kind, nx, ny, strength, **facts):
        id = len(nodes)
        nodes.append(dict(id=id, kind=kind, x=nx, y=ny, visibility=0,
                          scan=dict(threshold=draw(0, 1023), difficulty=strength), **facts))
        return id

    def add_edge(edges, start, finish):
        draw(0, 1023)
        edges.append((start, finish))

    def draw_section(level, origin, turns=0):
        choice = draw(0, 6 if level == 0 else 5)
        layouts = LOCK_LAYOUTS if level == 0 else LEVEL_ONE_LAYOUTS
        return section(level, choice, *layouts[choice], origin=origin, turns=turns)

    if (level, choice) == (2, 0):
        left, left_exit, edges = draw_section(0, (40, 270))
        guard = junction("lock", 300, 445, 3, lock_state=dict(enabled=True, auxiliary=False))
        main_password = password(3)
        output = junction("main-server", 375, 530, 3)
        add_edge(edges, left_exit, guard)
        add_edge(edges, guard, output)
        right, right_exit, right_edges = draw_section(1, (470, 210))
        edges.extend(right_edges)
        end = nodes[right_exit]
        credentials = dict(password=password(3), difficulty=150, cypher_difficulty=180,
                           password_level=10, cypher_level=10, locks=[guard, None, None])
        control = junction("authentication", end["x"] + 90, end["y"] + 55, 3, authentication=credentials)
        add_edge(edges, right_exit, control)
        entrance = junction("hub", 275, 105, 1)
        add_edge(edges, entrance, left)
        add_edge(edges, entrance, right)
    elif (level, choice) == (2, 1):
        entrance, first_exit, edges = draw_section(1, (40, 160))
        second, second_exit, second_edges = draw_section(0, (445, 240), turns=3)
        for _ in second_edges:
            draw(0, 1023)
        edges.extend(second_edges)
        main_password = password(3)
        output = junction("main-server", 710, 355, 3)
        add_edge(edges, first_exit, second)
        add_edge(edges, second_exit, output)
    elif level == 2:
        origins = ([(60, 290), (340, 290), (620, 290)] if choice == 2 else
                   [(15, 170), (15, 455), (550, 335)])
        entrances, guards, edges = [], [], []
        for origin in origins:
            entrance, exit_id, part_edges = draw_section(0, origin)
            entrances.append(entrance)
            exit_node = nodes[exit_id]
            guard = junction("lock", exit_node["x"] + 42, exit_node["y"] + 44, 3,
                             lock_state=dict(enabled=True, auxiliary=False))
            guards.append(guard)
            edges.extend(part_edges)
            add_edge(edges, exit_id, guard)
        hx, hy = (460, 160) if choice == 2 else (355, 345)
        entrance = junction("hub", hx, hy, 1)
        main_password = password(1)
        output = junction("main-server", hx + 105, hy - 40, 1, main_server_guards=guards)
        for endpoint in [*entrances, output]:
            add_edge(edges, entrance, endpoint)
    elif level >= 3:
        grid, edges, output = UPPER_LAYOUTS[choice]
        layout = [(40 + col * 90, 100 + row * 90, kind) for col, row, kind, _ in grid]
        entrance, output, edges = section(level, choice, layout, edges, output, grid=grid)
    else:
        layouts = LOCK_LAYOUTS if level == 0 else LEVEL_ONE_LAYOUTS
        entrance, output, edges = section(level, choice, *layouts[choice])

    router = len(nodes)
    nodes.append(dict(id=router, kind="router", x=nodes[entrance]["x"] - 70, y=nodes[entrance]["y"] - 100,
                      visibility=2, scan=dict(threshold=draw(0, 1023), difficulty=1)))
    draw(0, 1023)
    merged_edges = [*edges, (router, entrance)]
    if level < 2:
        main_password = password(1)
        main = len(nodes)
        nodes.append(dict(id=main, kind="main-server", x=nodes[output]["x"] + 70, y=nodes[output]["y"] + 120,
                          visibility=0, scan=dict(threshold=draw(0, 1023), difficulty=1)))
        draw(0, 1023)
        merged_edges.append((output, main))
    rotation = draw(0, 3)
    pivot = ((110, 200), (147, 237), (160, 220), (180, 320), (180, 320))[level]
    for node in nodes:
        dx, dy = node["x"] - pivot[0], node["y"] - pivot[1]
        rx, ry = [(dx, dy), (-dy, dx), (-dx, -dy), (dy, -dx)][rotation]
        node.update(x=pivot[0] + rx, y=pivot[1] + ry)

    links = [dict(**{"from": a}, to=b, visibility=0, probe=dict(threshold=draw(0, 1023), difficulty=1))
             for a, b in merged_edges]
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
    locations = [*before["hosts"], {"address": address}]
    locations.extend(aliases)
    address_index = [host["address"] for host in preorder(locations, "address")]
    sources = [address_index[draw(0, len(address_index) - 1)] for _ in range(draw(0, 9))]
    admin = complex_password()
    return dict(address=address, x=x, y=y, seed=random.state, topology=dict(nodes=nodes, links=links), choice=choice,
                rotation=rotation, output=output, level=level, main_password=main_password, capacity=capacity, files=files,
                sources=sources, aliases=aliases, admin=admin)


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
    assert actual["masks"] == 1
    assert actual["reads"] == bool(want["address"])
    if not want["address"]:
        assert dict(after, random_state=before["random_state"]) == before
        return want

    host = after["hosts"][len(before["hosts"])]
    computer = after["company_world"]["computers"][-1]
    for alias, expected_alias in zip(after["hosts"][len(before["hosts"]) + 1:], want["aliases"], strict=True):
        assert {key: alias[key] for key in expected_alias} == expected_alias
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
    terminal = 'host.lan_node("77.8.9.10", "terminal", 50, 40, 0, 80, 1, "custom-terminal")\n'
    returned = 'return "77.8.9.10"'
    for name, body in {
        "custom": computer + router + returned,
        "custom-dial-up": computer + router + modem + dial_up + returned,
        "no-dial-up": computer + router + modem + returned,
        "duplicate-dial-up": computer + router + modem + dial_up + dial_up + returned,
        "bad-dial-up-node": computer + router + dial_up.replace('", 1,', '", 0,') + returned,
        "bad-terminal-note": computer + router + modem + dial_up + terminal +
        'host.lan_terminal_dial_up("77.8.9.10", 2, 0); ' + returned,
        "custom-locks": computer + router + auth +
        'host.lan_authentication("77.8.9.10", 1, "custom-gate", 2, 4, -1, -1, 2); return "77.8.9.10"',
        "bad-lock-slot": computer + router + auth +
        'host.lan_authentication("77.8.9.10", 1, "custom-gate", 2, 4, 0, -1, -1); return "77.8.9.10"',
        "no-auth-state": computer + router + auth + 'return "77.8.9.10"',
        "error": computer + router + 'error("internal-factory-private")',
        "partial": computer + router + 'return ""',
        "existing": 'return "10.20.30.41"',
        "bad-link": computer + router + 'host.lan_link("77.8.9.10", 0, 1, 3, 3, 1); return "77.8.9.10"',
        "no-radio-frequency": computer + router +
        'host.lan_node("77.8.9.10", "radio-receiver", 20, 30, 0, 43, 1, ""); ' + returned,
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
        level_one = [dict(seed=seed, size=10 if seed % 2 else 19) for seed in [*range(1, 97), 132]]
        cases.extend(level_one)
        cases.extend(dict(seed=seed, size=20 if seed % 2 else 29) for seed in range(1, 97))
        upper = [3, 5, 6, 24, 2, 4, 7, 1, 32, 38, 35, 37, 33, 44, 50, 34, 9, 14, 25, 41, 42]
        for size in (30, 40):
            for index, seed in enumerate(upper):
                company_size = size if index % 2 == 0 else size + (9 if size == 30 else 1)
                cases.append(dict(seed=seed, size=company_size, save=size == 40 and seed == 32))
        cases.append(dict(size=2**31 - 1))
        cases.extend(dict(provider=name, missing_mask=True) for name in ["custom", "custom-locks", "custom-dial-up"])
        cases.append(dict(reject=True, cancelled=True))
        cases.extend(dict(provider=name, reject=True)
                     for name in ["error", "partial", "existing", "bad-link", "bad-lock-slot", "no-auth-state",
                                  "no-dial-up", "duplicate-dial-up", "bad-dial-up-node", "bad-terminal-note",
                                  "no-radio-frequency"])
        write_json(root / "cases.json", cases)
        result = subprocess.run([str(binary), str(data), str(base), str(root), "--lan"],
                                text=True, capture_output=True, timeout=240)
        assert result.returncode == 0, result.stderr
        observed = json.loads((root / "observed.json").read_text())
        modeled = [verify(case, item) for case, item in zip(cases, observed, strict=True)]
        generated = [vector for vector in modeled if vector and vector["address"]]
        assert {(v["level"], v["choice"], v["rotation"]) for v in generated} == {
            (level, choice, rotation)
            for level, choices in [(0, range(7)), (1, LEVEL_ONE_LAYOUTS), (2, range(4)), (3, UPPER_LAYOUTS), (4, UPPER_LAYOUTS)]
            for choice in choices for rotation in range(4)}
        assert {node["id"] for v in generated if (v["level"], v["choice"]) == (1, 4)
                for node in v["topology"]["nodes"] if node.get("terminal_radio") == 10} == {7, 8}
        assert {v["output"] for v in generated if (v["level"], v["choice"]) == (0, 0)} == set(range(1, 5))
        save = next(item["actual"]["after"] for case, item in zip(cases, observed, strict=True) if case.get("save"))
        assert save["company_world"]["computers"][-1]["layout"] == "lan-router"
        saved_nodes = save["company_world"]["computers"][-1]["lan_topology"]["nodes"]
        assert saved_nodes[1]["terminal_radios"] == [3, 6, 9]
        assert saved_nodes[12]["main_server_guards"] == [5, 8, 11]
        restored = subprocess.run([str(binary), str(data), str(base), str(root), "--lan-inspect"],
                                  text=True, capture_output=True, timeout=30)
        assert restored.returncode == 0, restored.stderr
        assert json.loads((root / "restored.json").read_text()) == save
        print(f"{len(cases)} LAN layouts, ordered draws, provider rollback and saved inspection passed")
