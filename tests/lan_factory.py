# SPDX-License-Identifier: GPL-3.0-or-later
"""LAN layout draws, candidate isolation and fresh-process inspection."""
import copy
import json
from pathlib import Path
import struct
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
LEVEL_ZERO_ANCHORS = {
    0: [(0.2, 1, 0.5, 0), (0.4, 1, 0.5, 0), (0.6, 1, 0.5, 0), (0.8, 1, 0.5, 0)],
    1: [(0.5, 1, 0.5, 0), (1, 0.5, 0.5, 0)],
    2: [(1, 0.5, 0.5, 0), (0, 0.5, 1, 0.5), (0.5, 1, 0.5, 0)],
    3: [(1, 0.5, 0.5, 0), (0.5, 1, 0.5, 0), (0, 0.5, 0.5, 0), (0.5, 1, 0, 0.5), (1, 0.5, 0, 0.5)],
    4: [(1, 0.5, 0, 0.5), (1, 0.5, 0, 0.5), (0.5, 1, 0.5, 0)],
    5: [(0.25, 1, 1, 0.5), (0.5, 1, 1, 0.5), (0.75, 1, 1, 0.5), (1, 0.5, 0.5, 0)],
    6: [(0.5, 1, 0.5, 0), (1, 0.5, 0, 0.5), (0.5, 1, 0, 0.5)],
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
    3: ([(78, 100, "hub"), (10, 100, "terminal"), (10, 236, "authentication"), (98, 236, "lock"),
         (78, 304, "radio-transmitter"), (214, 168, "radio-receiver")],
        [(0, 1), (0, 2), (0, 3), (3, 4)], 5),
    4: ([(10, 100, "hub"), (214, 100, "radio-transmitter"), (10, 276, "authentication"),
         (146, 276, "lock"), (146, 168, "hub"), (78, 156, "terminal"),
         (78, 196, "terminal"), (78, 236, "terminal"), (146, 335, "radio-receiver")],
        [(0, 2), (2, 3), (0, 1), (1, 3), (3, 4), (4, 5), (4, 6), (4, 7)], 8),
    5: ([(10, 100, "hub"), (10, 304, "terminal"), (146, 100, "authentication"), (146, 236, "lock"),
         (146, 304, "terminal"), (214, 100, "modem")], [(0, 1), (0, 2), (0, 3), (3, 4)], 5),
}
# A 300-unit level-one section at the same origin, before any outer placement.
LEVEL_ONE_WIDE_POSITIONS = {
    0: [(160, 100), (10, 250), (160, 340), (290, 340), (160, 180), (160, 230), (160, 280)],
    1: [(160, 100), (10, 250), (160, 250), (290, 360), (160, 360)],
    2: [(10, 175), (85, 175), (160, 175), (235, 175), (160, 100), (160, 250), (160, 325), (85, 325)],
    3: [(85, 100), (10, 100), (10, 250), (105, 250), (85, 325), (235, 175)],
    4: [(10, 100), (235, 100), (10, 290), (160, 290), (160, 175), (85, 170), (85, 210), (85, 250), (160, 360)],
    5: [(10, 100), (10, 325), (160, 100), (160, 250), (160, 325), (235, 100)],
}
LEVEL_ONE_ANCHORS = {
    0: [(0, 0.5, 0.5, 0), (0.5, 1, 0, 0.5), (1, 0.5, 0.5, 0), (0, 0.5, 1, 0.5),
        (1, 0.25, 0, 0.5), (1, 0.5, 0, 0.5), (1, 0.75, 0, 0.5)],
    1: [(0.2, 1, 0.5, 0), (0.5, 1, 0.5, 0), (0.5, 1, 0, 0.5), (1, 0.5, 0.5, 0), (0, 0.5, 1, 0.5)],
    2: [(1, 0.5, 0, 0.5), (1, 0.5, 0, 0.5), (1, 0.5, 0, 0.5), (0.5, 0, 0.5, 1),
        (0.5, 1, 0.5, 0), (0.5, 1, 0.5, 0), (0, 0.5, 1, 0.5)],
    3: [(0, 0.5, 1, 0.5), (0.3, 1, 0.5, 0), (0.7, 1, 0.5, 0), (0.5, 1, 0.5, 0)],
    4: [(0.5, 1, 0.5, 0), (1, 0.5, 0, 0.5), (1, 0.5, 0, 0.5), (0.5, 1, 1, 0.5),
        (0.5, 0, 0.5, 1), (0, 0.25, 1, 0.5), (0, 0.5, 1, 0.5), (0, 0.75, 1, 0.5)],
    5: [(0.25, 1, 0.5, 0), (1, 0.5, 0, 0.5), (0.5, 1, 0.5, 0), (0.5, 1, 0.5, 0)],
}
LEVEL_ONE_AUTH_LOCKS = {0: {2: 3}, 1: {2: 1}, 2: {1: 2, 5: 6}, 3: {2: 3}, 4: {2: 3}, 5: {2: 3}}
LEVEL_ONE_DIFFICULTIES = {
    0: (1, 1, 2, 2, 1, 1, 1), 1: (1, 1, 2, 1, 2), 2: (1, 1, 1, 1, 1, 2, 2, 2),
    3: (1, 1, 2, 2, 2, 3), 4: (1, 1, 2, 2, 3, 3, 3, 3, 3), 5: (1, 1, 2, 2, 2, 3),
}
LEVEL_ONE_ALLOWED_SUBNETS = {(0, 2): [4, 5, 6], (2, 5): [3], (5, 2): [1]}


def expected(case, before):
    random = ConstructorRandom(before["random_state"])
    level = min(case.get("size", 3) // 10, 4)

    def discovery_threshold():
        return random.scaled(1024)

    def placement(occupied):
        for _ in range(33):
            x, y = random.scaled(593), random.scaled(314)
            if not any(abs(x - px) <= 1 and abs(y - py) <= 1 for px, py in occupied):
                break
        return x, y

    occupied = [(h["x"], h["y"]) for h in before["hosts"]]
    x, y = placement(occupied)
    address = ".".join(map(str, reversed([random.scaled(1000) for _ in range(4)])))
    choice = random.scaled((7, 6, 4, 4, 4)[level])
    easy = ["god", "admin", "password", "love", "secure"]
    words = [word.encode() for word in case.get("words", ["alpha", "beta", "gamma"])]
    def complex_password():
        assert len(random.password_word(words)) <= 8
        password = bytearray(random.password_word(words).ljust(8, b"\0"))
        for _ in range(random.scaled(5)):
            index = random.scaled(8)
            password[index] = 97 + random.scaled(26)
        return bytes(password).split(b"\0", 1)[0].decode()
    def password(strength):
        if strength == 1:
            return easy[random.scaled(5)]
        if strength == 2:
            return random.password_word(words).decode()
        return complex_password()
    nodes, aliases = [], []
    wire_anchors = {}
    level_one_spans = set()
    main_password = None
    reserved_channels = set()
    radio_retries = 0

    def receiver_frequency():
        nonlocal radio_retries
        ghz = 140 + random.scaled(40)
        while ghz in reserved_channels:
            radio_retries += 1
            ghz = 140 + random.scaled(40)
        reserved_channels.add(ghz)
        return ghz * 10 + random.scaled(10)

    def modem_password(id, difficulty):
        positions = [*occupied, (x, y), *((alias["x"], alias["y"]) for alias in aliases)]
        mx, my = placement(positions)
        digits = "".join(str(random.scaled(10)) for _ in range(10))[::-1]
        aliases.append(dict(address=f"0{digits[:4]}-{digits[4:]}", x=mx, y=my,
                            lan_dial_up=dict(computer=address, node=id)))
        return dict(password=password(difficulty), difficulty=200)

    def single(value):
        return struct.unpack("f", struct.pack("f", value))[0]

    def rotated_anchors(anchors, turns):
        fx, fy, tx, ty = map(single, anchors)
        for _ in range(turns):
            fx, fy, tx, ty = single(1 - fy), fx, single(1 - ty), tx
        return fx, fy, tx, ty

    def rotate_node(node, pivot, turns):
        dx, dy = node["x"] - pivot[0], node["y"] - pivot[1]
        rx, ry = [(dx, dy), (-dy, dx), (-dx, -dy), (dy, -dx)][turns]
        node.update(x=pivot[0] + rx, y=pivot[1] + ry)

    def section(level, choice, layout, edges, output, origin=(10, 100), turns=0, span=275):
        if level == 1:
            level_one_spans.add((choice, span))
        first = len(nodes)
        local_nodes = []
        for index, (nx, ny, kind) in enumerate(layout):
            if level == 1 and span == 300:
                nx, ny = LEVEL_ONE_WIDE_POSITIONS[choice][index]
            node = dict(id=index, kind=kind, x=nx, y=ny, visibility=0)
            open_lock = (level, choice, index) in {(0, 3, 1), (0, 6, 0)}
            difficulty = (LEVEL_ONE_DIFFICULTIES[choice][index] if level == 1 else
                          2 if kind in {"authentication", "isolation-bridge", "modem"} or (kind == "lock" and not open_lock)
                          else 1)
            if level == 1 and (choice, index) in LEVEL_ONE_ALLOWED_SUBNETS:
                node["valid_subnets"] = LEVEL_ONE_ALLOWED_SUBNETS[choice, index]
            if kind == "terminal":
                node["terminal_password"] = dict(password=password(difficulty), difficulty=75)
                if level == 1 and choice == 5 and index == 4:
                    node["terminal_dial_up"] = 5
            if level == 0 and choice == 5 and index == 4:
                node["valid_subnets"] = [1, 2, 3]
            if kind == "authentication":
                target = LEVEL_ONE_AUTH_LOCKS[choice][index] if level == 1 else output
                node["authentication"] = dict(password=password(difficulty), difficulty=150, cypher_difficulty=180,
                                              password_level=10, cypher_level=10, locks=[target, None, None])
            if kind == "lock":
                node["lock_state"] = dict(enabled=not open_lock, auxiliary=False)
            if kind == "isolation-bridge":
                node["isolation_locks"] = [1, 3] if level == 1 else [0 if choice == 6 else 1, 2]
            if kind == "modem":
                node["modem_password"] = modem_password(first + index, difficulty)
            node["scan"] = dict(threshold=discovery_threshold(), difficulty=difficulty)
            local_nodes.append(node)
        if level == 1 and choice in {3, 4}:
            local_nodes[output]["receiver_frequency"] = receiver_frequency()
            clue = 1 if choice == 3 else 5 + random.scaled(3)
            local_nodes[clue]["terminal_radio"] = output
        for _ in edges:
            discovery_threshold()
        if output is None:
            output = 1 + random.scaled(4)
        half = 100 if level == 0 else span // 2
        pivot = (origin[0] + half, origin[1] + half)
        for node in local_nodes:
            node["x"] += origin[0] - 10
            node["y"] += origin[1] - 100
            rotate_node(node, pivot, turns)
            node["id"] += first
            for key in ("terminal_radio", "terminal_dial_up"):
                if key in node:
                    node[key] += first
            for key in ("valid_subnets", "isolation_locks", "terminal_radios"):
                if key in node:
                    node[key] = [first + id for id in node[key]]
            if "authentication" in node:
                auth = node["authentication"]
                auth["locks"] = [None if id is None else first + id for id in auth["locks"]]
        nodes.extend(local_nodes)
        section_edges = [(first + a, first + b) for a, b in edges]
        anchor_pairs = (LEVEL_ZERO_ANCHORS if level == 0 else LEVEL_ONE_ANCHORS)[choice]
        for edge, anchors in zip(section_edges, anchor_pairs, strict=True):
            wire_anchors[edge] = rotated_anchors(anchors, turns)
        return first, first + output, section_edges

    def junction(kind, nx, ny, strength, **facts):
        id = len(nodes)
        nodes.append(dict(id=id, kind=kind, x=nx, y=ny, visibility=0,
                          scan=dict(threshold=discovery_threshold(), difficulty=strength), **facts))
        return id

    def add_edge(edges, start, finish, anchors):
        discovery_threshold()
        endpoints = (start, finish)
        edges.append(endpoints)
        wire_anchors[endpoints] = anchors

    def draw_section(level, origin, turns=0, span=275):
        choice = random.scaled(7 if level == 0 else 6)
        layouts = LOCK_LAYOUTS if level == 0 else LEVEL_ONE_LAYOUTS
        return section(level, choice, *layouts[choice], origin=origin, turns=turns, span=span)

    if (level, choice) == (2, 0):
        left, left_exit, edges = draw_section(0, (0, 50))
        guard = junction("lock", 100, 350, 3, lock_state=dict(enabled=True, auxiliary=False))
        main_password = password(3)
        output = junction("main-server", 200, 350, 3)
        add_edge(edges, left_exit, guard, (0.5, 1, 0.5, 0))
        add_edge(edges, guard, output, (1, 0.5, 0, 0.5))
        right, right_exit, right_edges = draw_section(1, (250, 50))
        edges.extend(right_edges)
        credentials = dict(password=password(3), difficulty=150, cypher_difficulty=180,
                           password_level=10, cypher_level=10, locks=[guard, None, None])
        control = junction("authentication", 600, 200, 3, authentication=credentials)
        add_edge(edges, right_exit, control, (1, 0.5, 0, 0.5))
        entrance = junction("hub", 200, 0, 1)
        add_edge(edges, entrance, left, (0, 0.5, 0.5, 0))
        add_edge(edges, entrance, right, (1, 0.5, 0.5, 0))
    elif (level, choice) == (2, 1):
        entrance, first_exit, edges = draw_section(1, (0, 0))
        second, second_exit, second_edges = draw_section(0, (325, 0), turns=3)
        for _ in second_edges:
            discovery_threshold()
        edges.extend(second_edges)
        main_password = password(3)
        output = junction("main-server", 600, 0, 3)
        add_edge(edges, first_exit, second, (1, 0.5, 0, 0.5))
        add_edge(edges, second_exit, output, (1, 0.5, 0, 0.5))
    elif level == 2:
        entrances, guards, edges = [], [], []
        for origin, guard_x in zip(((0, 150), (250, 150), (500, 150)), (150, 400, 650), strict=True):
            entrance, exit_id, part_edges = draw_section(0, origin)
            entrances.append(entrance)
            guard = junction("lock", guard_x, 400, 3, lock_state=dict(enabled=True, auxiliary=False))
            guards.append(guard)
            edges.extend(part_edges)
            add_edge(edges, exit_id, guard, (0.5, 1, 0.5, 0))
        entrance = junction("hub", 350, 0, 1)
        main_password = password(1)
        output = junction("main-server", 450, 0, 1, main_server_guards=guards)
        for destination, anchor_x in zip(entrances, (0.1, 0.3, 0.5), strict=True):
            add_edge(edges, entrance, destination, (anchor_x, 1, 0.5, 0))
        add_edge(edges, entrance, output, (1, 0.5, 0, 0.5))
    elif level >= 3 and choice == 0:
        starts, exits, edges = [], [], []
        for tier, origin, turns in ((1, (0, 0), 0), (0, (325, 0), 3),
                                    (0, (550, 200), 0), (1, (800, 350), 3)):
            start, end, part_edges = draw_section(tier, origin, turns=turns)
            if turns:
                for _ in part_edges:
                    discovery_threshold()
            starts.append(start)
            exits.append(end)
            edges.extend(part_edges)
        entrance = starts[0]
        main_password = password(3)
        output = junction("main-server", 1100, 150, 3)
        joins = ((1, 0.5, 0, 0.5), (1, 0.5, 0.5, 0), (0.5, 1, 0, 0.5), (1, 0.5, 0.5, 1))
        for start, finish, anchors in zip(exits, [*starts[1:], output], joins, strict=True):
            add_edge(edges, start, finish, anchors)
    elif level >= 3 and choice == 1:
        left, left_exit, edges = draw_section(1, (0, 50))
        note = junction("terminal", 275, 400, 3,
                        terminal_password=dict(password=password(3), difficulty=75))
        add_edge(edges, left_exit, note, (0.5, 1, 0.5, 0))
        middle, middle_exit, middle_edges = draw_section(1, (330, 300), span=300)
        edges.extend(middle_edges)
        modem = junction("modem", 480, 100, 3, modem_password=modem_password(len(nodes), 3))
        nodes[note]["terminal_dial_up"] = modem
        gate = junction("lock", 480, 200, 3, lock_state=dict(enabled=True, auxiliary=False))
        add_edge(edges, modem, gate, (0.5, 1, 0.5, 0))
        add_edge(edges, gate, middle, (0.5, 1, 0.5, 0))
        main_password = password(3)
        output = junction("main-server", 630, 650, 3)
        add_edge(edges, middle_exit, output, (0.5, 1, 0.5, 0))
        right, right_exit, right_edges = draw_section(1, (660, 50))
        edges.extend(right_edges)
        credentials = dict(password=password(3), difficulty=150, cypher_difficulty=180,
                           password_level=10, cypher_level=10, locks=[gate, None, None])
        control = junction("authentication", 960, 400, 3, authentication=credentials)
        add_edge(edges, right_exit, control, (0.5, 1, 0.5, 0))
        entrance = junction("hub", 480, 0, 1)
        add_edge(edges, entrance, left, (0, 0.5, 0.5, 0))
        add_edge(edges, entrance, right, (1, 0.5, 0.5, 0))
    elif level >= 3 and choice == 2:
        receivers, controls, edges = [], [], []
        branch_geometry = (((0, 100), (100, 0), (350, 400), (150, 250), 1),
                           ((900, 60), (1000, 0), (1250, 400), (1050, 210), 3),
                           ((460, 500), (575, 400), (800, 900), (610, 650), 0))
        for origin, receiver_pos, control_pos, pivot, turns in branch_geometry:
            receiver = junction("radio-receiver", *receiver_pos, 1)
            start, end, branch = draw_section(1, origin, span=300)
            control = junction("authentication", *control_pos, 1,
                               authentication=dict(password=password(1), difficulty=150, cypher_difficulty=180,
                                                   password_level=10, cypher_level=10, locks=[None, None, None]))
            add_edge(branch, receiver, start, (0.5, 1, 0.5, 0))
            add_edge(branch, end, control, (1, 0.5, 0, 0.5))
            nodes[receiver]["receiver_frequency"] = receiver_frequency()
            for _ in branch:
                discovery_threshold()
            for node in nodes[receiver:]:
                rotate_node(node, pivot, turns)
            for edge in branch:
                wire_anchors[edge] = rotated_anchors(wire_anchors[edge], turns)
            edges.extend(branch)
            receivers.append(receiver)
            controls.append(control)
        entrance = junction("hub", 610, 0, 1)
        left = junction("terminal", 460, 150, 1, terminal_password=dict(password=password(1), difficulty=75),
                        terminal_radios=receivers)
        right = junction("terminal", 760, 150, 1, terminal_password=dict(password=password(1), difficulty=75))
        transmitter = junction("radio-transmitter", 610, 300, 1)
        guards = [junction("lock", x, y, 1, lock_state=dict(enabled=True, auxiliary=False))
                  for x, y in ((515, 100), (720, 100), (610, 240))]
        for control, guard in zip(controls, guards, strict=True):
            nodes[control]["authentication"]["locks"][0] = guard
        main_password = password(1)
        output = junction("main-server", 610, 150, 1, main_server_guards=guards)
        joins = (
            (entrance, left, (0, 0.3, 0.5, 0)),
            (left, transmitter, (0.5, 1, 0, 0.5)),
            (entrance, right, (1, 0.3, 0.5, 0)),
            (right, transmitter, (0.5, 1, 1, 0.5)),
            (entrance, guards[0], (0, 0.7, 0.5, 0)),
            (entrance, guards[1], (1, 0.7, 0.5, 0)),
            (entrance, output, (0.5, 1, 0.5, 0)),
            (guards[0], output, (1, 0.5, 0, 0.5)),
            (guards[1], output, (0, 0.5, 1, 0.5)),
            (transmitter, guards[2], (0.5, 0, 0.5, 1)),
            (guards[2], output, (0.5, 0, 0.5, 1)),
        )
        for start, end, anchors in joins:
            add_edge(edges, start, end, anchors)
    elif level >= 3:
        entrance, first_exit, edges = draw_section(0, (0, 0))
        second, second_exit, second_edges = draw_section(1, (0, 275), span=300)
        third, third_exit, third_edges = draw_section(1, (340, 275), turns=3, span=300)
        for _ in third_edges:
            discovery_threshold()
        edges.extend(second_edges)
        edges.extend(third_edges)
        main_password = password(3)
        output = junction("main-server", 500, 150, 3)
        add_edge(edges, first_exit, second, (0.5, 1, 0.5, 0))
        add_edge(edges, second_exit, third, (1, 0.5, 0, 0.5))
        add_edge(edges, third_exit, output, (0.5, 0, 0.5, 1))
    else:
        layouts = LOCK_LAYOUTS if level == 0 else LEVEL_ONE_LAYOUTS
        entrance, output, edges = section(level, choice, *layouts[choice])

    router = len(nodes)
    nodes.append(dict(id=router, kind="router", x=nodes[entrance]["x"] - 70, y=nodes[entrance]["y"] - 100,
                      visibility=2, scan=dict(threshold=discovery_threshold(), difficulty=1)))
    discovery_threshold()
    merged_edges = [*edges, (router, entrance)]
    if level < 2:
        main_password = password(1)
        main = len(nodes)
        nodes.append(dict(id=main, kind="main-server", x=nodes[output]["x"] + 70, y=nodes[output]["y"] + 120,
                          visibility=0, scan=dict(threshold=discovery_threshold(), difficulty=1)))
        discovery_threshold()
        merged_edges.append((output, main))
    rotation = random.scaled(4)
    if level == 2:
        pivot = ((300, 150), (350, 150), (350, 200), (350, 200))[choice]
    elif level >= 3:
        pivot = ((600, 300), (500, 350), (610, 150), (320, 270))[choice]
    else:
        pivot = ((110, 200), (147, 237))[level]
    for node in nodes:
        rotate_node(node, pivot, rotation)

    links = [dict(**{"from": a}, to=b, visibility=0, probe=dict(threshold=discovery_threshold(), difficulty=1))
             for a, b in merged_edges]
    for boundary in merged_edges[len(edges):]:
        wire_anchors[boundary] = (0.5, 1, 0.5, 0)
    for endpoints, edge in zip(merged_edges, links, strict=True):
        offsets = rotated_anchors(wire_anchors[endpoints], rotation)
        edge["anchors"] = {"from": list(offsets[:2]), "to": list(offsets[2:])}
    capacity = int(random.normal(100, 40))
    used, files = 0, []
    for _ in range(int(random.normal(10, 5))):
        kind = random.scaled(2) + 1
        size = int(random.normal(6, 4))
        encryption, compression = random.scaled(2), random.scaled(2)
        title = f"Fix-{'data' if kind == 1 else 'prog'}-{random.scaled(99999)}"
        if compression:
            compression = random.scaled(5)
        if encryption:
            encryption = random.scaled(5)
        if used + size <= capacity:
            files.append(dict(title=title, type=kind, size=size, encrypted=encryption,
                              compressed=compression, version=1.0, software_type=0))
            used += size
    locations = [*before["hosts"], {"address": address}]
    locations.extend(aliases)
    address_index = [host["address"] for host in preorder(locations, "address")]
    sources = [address_index[random.scaled(len(address_index))] for _ in range(random.scaled(10))]
    admin = complex_password()
    return dict(address=address, x=x, y=y, seed=random.state, topology=dict(nodes=nodes, links=links), choice=choice,
                rotation=rotation, output=output, level=level, main_password=main_password, capacity=capacity, files=files,
                sources=sources, aliases=aliases, admin=admin, radio_retries=radio_retries,
                level_one_spans=level_one_spans)


def verify(case, item):
    before, actual = item["before"], item["actual"]
    provider = case.get("provider")
    if case.get("reject"):
        assert actual.get("error"), (case, actual)
        if case.get("cancelled"):
            assert actual["failure"] == 4
        return None
    assert "error" not in actual, (case, actual.get("error"))
    after = actual["after"]
    if provider in {"custom", "custom-locks", "custom-dial-up", "custom-anchors"}:
        assert actual["address"] == "77.8.9.10"
        assert actual["reads"] == actual["masks"] == 0 and after["random_state"] == before["random_state"]
        topology = after["company_world"]["computers"][-1]["lan_topology"]
        nodes = topology["nodes"]
        if provider == "custom-anchors":
            assert topology["links"] == [{
                "from": 0, "to": 1, "visibility": 3, "probe": {"threshold": 43, "difficulty": 1},
                "anchors": {"from": [0.25, 1], "to": [0.75, 0]},
            }]
        elif provider == "custom-locks":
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
    hub = 'host.lan_node("77.8.9.10", "hub", 50, 40, 2, 80, 1, "")\n'
    anchored = 'host.lan_anchored_link("77.8.9.10", 0, 1, 3, 43, 1, 0.25, 1.0, 0.75, 0.0)\n'
    for name, body in {
        "custom": computer + router + returned,
        "custom-anchors": computer + router + hub + anchored + returned,
        "bad-anchor": computer + router + hub + anchored.replace("0.25", "-0.01") + returned,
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
        if name in {"custom-anchors", "bad-anchor"}:
            manifest["requires"].append("lan-link-anchors-v1")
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
        level_one = [dict(seed=seed, size=10 if seed % 2 else 19) for seed in [*range(1, 97), 132, 150]]
        cases.extend(level_one)
        cases.extend(dict(seed=seed, size=20 if seed % 2 else 29) for seed in range(1, 97))
        upper = [3, 5, 6, 24, 2, 4, 7, 1, 32, 38, 35, 37, 33, 44, 50, 34, 9, 14, 25, 41, 42, 1271, 428, 43]
        for size in (30, 40):
            for index, seed in enumerate(upper):
                company_size = size if index % 2 == 0 else size + (9 if size == 30 else 1)
                cases.append(dict(seed=seed, size=company_size))
        cases.extend(dict(seed=seed, size=size) for size, seed in
                     [(30, 8), (30, 13), (30, 21), (40, 8), (40, 13), (40, 21)])
        cases.extend(dict(seed=seed, size=size) for size in (30, 40) for seed in (16, 46))
        cases.append(dict(seed=107, size=40))
        cases.append(dict(seed=2897, size=40, save=True))
        cases.append(dict(seed=19116, size=30))
        cases.append(dict(size=2**31 - 1))
        cases.extend(dict(provider=name, missing_mask=True) for name in ["custom", "custom-locks", "custom-dial-up", "custom-anchors"])
        cases.append(dict(reject=True, cancelled=True))
        cases.extend(dict(provider=name, reject=True)
                     for name in ["error", "partial", "existing", "bad-link", "bad-anchor", "bad-lock-slot", "no-auth-state",
                                  "no-dial-up", "duplicate-dial-up", "bad-dial-up-node", "bad-terminal-note",
                                  "no-radio-frequency"])
        write_json(root / "cases.json", cases)
        result = subprocess.run([str(binary), str(data), str(base), str(root), "--lan"],
                                text=True, capture_output=True, timeout=240)
        assert result.returncode == 0, result.stderr
        observed = json.loads((root / "observed.json").read_text())
        modeled = [verify(case, item) for case, item in zip(cases, observed, strict=True)]
        generated = [vector for vector in modeled if vector and vector["address"]]
        assert any(v["radio_retries"] for v in generated), "No generated LAN retried a whole GHz channel"
        observed_spans = set().union(*(v["level_one_spans"] for v in generated))
        assert observed_spans == {(choice, span) for choice in LEVEL_ONE_LAYOUTS for span in (275, 300)}
        observed_rotations = {(v["level"], v["choice"], v["rotation"]) for v in generated}
        expected_rotations = {
            (level, choice, rotation)
            for level, choices in [(0, range(7)), (1, LEVEL_ONE_LAYOUTS), (2, range(4)), (3, range(4)), (4, range(4))]
            for choice in choices for rotation in range(4)}
        assert observed_rotations == expected_rotations, expected_rotations - observed_rotations
        assert {node["id"] for v in generated if (v["level"], v["choice"]) == (1, 4)
                for node in v["topology"]["nodes"] if node.get("terminal_radio") == 8} == {5, 6, 7}
        assert {v["output"] for v in generated if (v["level"], v["choice"]) == (0, 0)} == set(range(1, 5))
        save = next(item["actual"]["after"] for case, item in zip(cases, observed, strict=True) if case.get("save"))
        assert save["company_world"]["computers"][-1]["layout"] == "lan-router"
        saved_nodes = save["company_world"]["computers"][-1]["lan_topology"]["nodes"]
        assert saved_nodes[28]["terminal_radios"] == [0, 9, 18]
        assert saved_nodes[34]["main_server_guards"] == [31, 32, 33]
        restored = subprocess.run([str(binary), str(data), str(base), str(root), "--lan-inspect"],
                                  text=True, capture_output=True, timeout=30)
        assert restored.returncode == 0, restored.stderr
        assert json.loads((root / "restored.json").read_text()) == save
        print(f"{len(cases)} LAN layouts, ordered draws, provider rollback and saved inspection passed")
