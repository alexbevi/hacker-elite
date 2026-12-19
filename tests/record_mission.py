# SPDX-License-Identifier: GPL-3.0-or-later
"""Lua-authored record assignments/offers and deferred completion publication."""
import copy
import json
from pathlib import Path
import subprocess
import sys
import tempfile

from catalog_fixture import write_json
from gameplay_pack_fixture import gameplay_pack
from record_change_mission import fixtures as predicate_fixtures


def fixtures(root, base):
    model = json.loads((base / "manifest.json").read_text())
    for kind, target, feature in [("initial", "session.initialize", "session-initialize-v6"),
                                  ("board", "missions.board", "mission-board-v6")]:
        folder = root / kind
        m = gameplay_pack(folder)
        m["id"] = "org.example.record-" + kind
        m["requires"] += [feature, "messageformat-v1"]
        m["dependencies"] = {"org.hackerelite.base": model["version"]}
        d = copy.deepcopy(model["behaviors"][target]); d["script"] = "scripts/flow.lua"
        m["behaviors"] = {"flow": d}; m["replacements"] = {"org.hackerelite.base:" + target: "flow"}
        write_json(folder / "manifest.json", m)
        own = m["id"] + ":"
        messages = {"employer": "Uplink", "description": "Change the academic record", "public": "Fixture record job",
                    "details": {"format": "icu-mf1", "text": "Change {person}. Reply to {contact}.",
                                "arguments": {"person": "string", "contact": "string"}},
                    "money": "Authored money reason", "target": "Authored target information"}
        write_json(folder / "locales/en.json", {"format_version": 1, "locale": "en", "messages": messages})
        source = (base / model["behaviors"][target]["script"]).read_text()
        if kind == "initial":
            a = source.index("    host.mission(1,")
            b = source.index("    host.mission_link(1, test)", a)
            source = source[:a] + f'''    local own = "{own}"
    host.mission(1,4,2,101,own.."employer","internal@Uplink.net",own.."description",own.."details",test,"","")
    host.mission_record(1,"Zoë Person","University","Physics","Class 1")
    host.mission_detail_text(1,"person","Zoë Person")
    host.mission_contact(1,111,own.."money",own.."target","")
''' + source[b:]
        else:
            source = source.replace("initialize = function(next_id, date) host.bank(); return nil end,", f'''initialize = function(next_id,date)
      local own="{own}"
      host.bank()
      local id=host.offer(date,0,0,4,2,101,own.."employer","internal@Uplink.net",own.."description",own.."public",own.."details","128.185.0.4","","")
      host.offer_record(id,"Zoë Person","University","Physics","Class 1")
      host.offer_text(id,"details","person","Zoë Person")
      host.offer_contact(id,111,own.."money",own.."target","")
      host.offer_link(id,"128.185.0.4")
      return nil
    end,''')
        (folder / "scripts/flow.lua").write_text(source)
        variants = {"missing-objective": source.replace('host.mission_record(1,"Zoë Person","University","Physics","Class 1")', '')
                    if kind == "initial" else source.replace('host.offer_record(id,"Zoë Person","University","Physics","Class 1")', '')}
        record = 'host.mission_record(1,"Zoë Person","University","Physics","Class 1")' if kind == "initial" else 'host.offer_record(id,"Zoë Person","University","Physics","Class 1")'
        contact = 'host.mission_contact(1,111,own.."money",own.."target","")' if kind == "initial" else 'host.offer_contact(id,111,own.."money",own.."target","")'
        text = 'host.mission_detail_text(1,"person","Zoë Person")' if kind == "initial" else 'host.offer_text(id,"details","person","Zoë Person")'
        variants.update({"duplicate-objective": source.replace(record, record + ";" + record),
                         "duplicate-contact": source.replace(contact, contact + ";" + contact),
                         "duplicate-text": source.replace(text, text + ";" + text),
                         "phase-objective": record.replace("(id,", "(1,") + ";\n" + source,
                         "unknown-id": source.replace(record, record.replace("(1,", "(999,").replace("(id,", "(999,")),
                         "long-record": source.replace(record, record.replace("Zoë Person", "X" * 64)),
                         "contact-overflow": source.replace(contact, contact.replace(",111,", ",2147483648,")),
                         "wrong-family": source.replace("host.mission(1,4,", "host.mission(1,1,").replace("host.offer(date,0,0,4,", "host.offer(date,0,0,1,"),
                         "late-error": source.replace(record, record + ';error("record initializer stopped")'),
                         "old-feature": source})
        for name, value in variants.items():
            import shutil
            out = root / (kind + "-" + name)
            shutil.copytree(folder, out)
            (out / "scripts/flow.lua").write_text(value)
            if name == "old-feature":
                older = copy.deepcopy(m)
                older["requires"] = [({"session-initialize-v6": "session-initialize-v5", "mission-board-v6": "mission-board-v2"}).get(f, f) for f in older["requires"]]
                write_json(out / "manifest.json", older)
    predicate_fixtures(root / "predicates", base)
    folder = root / "rewards"; m = gameplay_pack(folder); m["id"] = "org.example.record-rewards"
    m["requires"].append("world-mail-v8"); m["dependencies"] = {"org.hackerelite.base": model["version"]}
    d = copy.deepcopy(model["behaviors"]["world.mail"]); d["script"] = "scripts/flow.lua"
    m["behaviors"] = {"flow": d}; m["replacements"] = {"org.hackerelite.base:world.mail": "flow"}
    write_json(folder / "manifest.json", m)
    source = (base / model["behaviors"]["world.mail"]["script"]).read_text()
    record_reward = "kind == 4 and -5"
    assert source.count(record_reward) == 1, "Cannot locate the record completion reward"
    source = source.replace(record_reward, "kind == 4 and 17")
    (folder / "scripts/flow.lua").write_text(source)
    import shutil
    for name in ["reward-error", "retired-mail"]:
        out = root / name; shutil.copytree(folder, out)
        if name == "reward-error":
            original = (base / model["behaviors"]["world.mail"]["script"]).read_text()
            (out / "scripts/flow.lua").write_text(original.replace("host.complete(index)", 'host.complete(index);error("record-delivery-private-marker")'))
        else:
            older = copy.deepcopy(m)
            older["requires"] = ["world-mail-v5" if f == "world-mail-v8" else f for f in older["requires"]]
            write_json(out / "manifest.json", older)


if __name__ == "__main__":
    binary, data, base = (Path(p).resolve() for p in sys.argv[1:4])
    with tempfile.TemporaryDirectory(prefix="hacker élite record delivery ") as directory:
        root = Path(directory); fixtures(root, base)
        command = [str(binary), str(data), str(base), str(root)]
        result = subprocess.run(command, capture_output=True, text=True, timeout=150)
        print(result.stdout, end="")
        assert "record-delivery-private-marker" not in result.stdout + result.stderr
        assert result.returncode == 0, result.stderr
        before = {p.relative_to(root): (p.read_bytes(), p.stat().st_mtime_ns)
                  for name in ["default-session", "custom-session"] for p in (root / name).rglob("*") if p.is_file()}
        subprocess.run(command + ["restart"], check=True, timeout=90)
        after = {p.relative_to(root): (p.read_bytes(), p.stat().st_mtime_ns)
                 for name in ["default-session", "custom-session"] for p in (root / name).rglob("*") if p.is_file()}
        assert before == after, "Read-only record-claim restoration wrote profiles"
