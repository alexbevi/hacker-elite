# SPDX-License-Identifier: GPL-3.0-or-later
"""Default actor ordering/facts and independently selected migration policies."""
from pathlib import Path
import copy
import json
import subprocess
import sys
import tempfile
from catalog_fixture import write_json
from gameplay_pack_fixture import behavior_script, gameplay_pack


def expected(before, custom=False):
    if before["company_world"] is None or before["population"] is None:
        return before.get("actor_world")
    known = before.get("actor_world")
    if known is not None:
        result = copy.deepcopy(known)
    else:
        companies = [c for c in before["company_world"]["companies"] if c["mailbox"]]
        fixed = ["Government", "OCP", "Steve Jackson Games", "Introversion Software", "Uplink"]
        prefix = [c for name in fixed for c in companies if c["name"] == name] if not custom else []
        rest = [c for c in companies if c not in prefix]
        ref = lambda c: {"kind": "mailbox", "company": c["name"]}
        result = {"order": [*[ref(c) for c in prefix], {"kind": "player"}, *[ref(c) for c in rest],
                    *[{"kind": "person", "person": p["id"]} for p in before["population"]["people"]]],
                  "mailboxes": [{"company": c["name"], "local_host": None, "status": None, "incoming_mail": None, "connection": None,
                                 "ratings": {field: None for field in
                                     ("uplink", "uplink_score", "neuromancer", "neuromancer_score", "credit")}} for c in companies]}
    companies = {c["name"]: c for c in before["company_world"]["companies"]}
    computers = {c["name"]: c["address"] for c in before["company_world"]["computers"]}
    fixed_hosts = {"OCP": "OCP remote monitoring system", "Steve Jackson Games": "Steve Jackson Games Server",
                   "Introversion Software": "Introversion Software"}
    for mailbox in result["mailboxes"]:
        if mailbox["local_host"] is None:
            name = mailbox["company"]
            if custom:
                value = "10.20.30.41"
            elif name in fixed_hosts:
                value = computers.get(fixed_hosts[name], "")
            elif name == "Uplink":
                roles = before.get("initialized_world")
                value = roles["roles"].get("uplink-internal", "") if roles else ""
            else:
                value = companies[name]["public_host"]
            if value:
                mailbox["local_host"] = value
        if mailbox["status"] is None:
            mailbox["status"] = -7 if custom else 0
    return result


def run(binary, data, base, root, cases, replacement=None):
    root = root / ("run-" + replacement.name if replacement else "run-base")
    root.mkdir()
    write_json(root / "cases.json", cases)
    args = [str(binary), str(data), str(base), str(root)]
    if replacement:
        args.append(str(replacement))
    value = subprocess.run(args, capture_output=True, text=True, timeout=120)
    assert value.returncode == 0, value.stderr
    assert value.stderr == "", value.stderr
    return json.loads(value.stdout)


if __name__ == "__main__":
    binary, data, base = (Path(p).resolve() for p in sys.argv[1:4])
    with tempfile.TemporaryDirectory(prefix="hacker élite actor preparation ") as folder:
        root = Path(folder)
        cases = [{}, {"opening": True}, {"fixed": True}, {"npc": True}, {"known": True}, {"partial": True},
                 {"empty": True}, {"limit": True}, {"no_company": True}, {"no_population": True}, {"cancelled": True}]
        for case, result in zip(cases, run(binary, data, base, root, cases), strict=True):
            want = {"error": True} if case.get("cancelled") else expected(result["before"])
            assert result["actual"] == want, (case, result["actual"], want)
        model = json.loads((base / "manifest.json").read_text())
        source = behavior_script(base, "world.actors").read_text()
        custom = '''return {prepare=function()
          if not host.order_known() then
            host.append_actor(0)
            for i=0,host.actor_count()-1 do if host.actor_kind(i)=="mailbox" then host.append_actor(i) end end
            for i=0,host.actor_count()-1 do if host.actor_kind(i)=="person" then host.append_actor(i) end end
          end
          for i=0,host.actor_count()-1 do if host.actor_kind(i)=="mailbox" then
            if not host.host_known(i) then host.set_host(i,"10.20.30.41") end
            if not host.status_known(i) then host.set_status(i,-7) end
          end end
          return nil
        end}'''
        scripts = {
            "custom": custom,
            "error": 'error("actor-private-error")',
            "late": source.replace('return nil', 'error("actor-private-error")'),
            "duplicate": source.replace('host.append_actor(player)', 'host.append_actor(player); host.append_actor(player)'),
            "missing": 'return {prepare=function() return nil end}',
            "foreign-host": source.replace('host.set_host(i, address)', 'host.set_host(i,"missing")'),
            "overwrite": 'return {prepare=function()host.set_host(3,"10.20.30.40")return nil end}',
            "bad-status": source.replace('host.set_status(i, 0)', 'host.set_status(i,2147483648)'),
            "read-unknown": 'return {prepare=function()host.status(0)return nil end}',
            "module-host": 'host.actor_count()\n' + source,
            "budget": 'return {prepare=function()while true do end end}',
            "no-rng": 'return {prepare=function()host.random(0,1)return nil end}',
            "person-write": 'return {prepare=function()host.set_status(1,0)return nil end}',
        }
        for name, script in scripts.items():
            pack = root / name
            manifest = gameplay_pack(pack)
            manifest.update(id="org.example.actor-policy", dependencies={"org.hackerelite.base": model["version"]})
            manifest["requires"].append("actor-world-v1")
            decl = copy.deepcopy(model["behaviors"]["world.actors"])
            decl["script"] = "scripts/flow.lua"
            manifest["behaviors"] = {"actors": decl}
            manifest["replacements"] = {"org.hackerelite.base:world.actors": "actors"}
            write_json(pack / "manifest.json", manifest)
            (pack / "scripts/flow.lua").write_text(script)
            chosen = [{}, {"partial": True}, {"known": True}, {"no_company": True}]
            if name == "custom":
                chosen += [{"opening": True}, {"fixed": True}, {"limit": True}]
            elif name in ("error", "late", "module-host", "budget"):
                chosen.append({"opening": True})
            for case, result in zip(chosen, run(binary, data, base, root, chosen, pack), strict=True):
                before = result["before"]
                if name == "custom":
                    want = expected(before, custom=True)
                elif case.get("known") or case.get("no_company"):
                    want = before.get("actor_world")
                elif case.get("partial") and name == "missing":
                    want = before["actor_world"]
                elif case.get("partial") and name in ("duplicate", "foreign-host"):
                    want = expected(before)
                else:
                    want = {"error": True}
                assert result["actual"] == want, (name, case, result["actual"], want)
        print(f"{len(cases)} native/missing-state vectors and {len(scripts)} replacement/failure policies passed")
