# SPDX-License-Identifier: GPL-3.0-or-later
"""Check monthly membership charges, fresh-process continuation and Desktop mail."""

import copy
import json
from pathlib import Path
import subprocess
import sys
import tempfile

from catalog_fixture import replace_text, write_json
from catalog_selection_fixture import translation_fixture
from desktop_connection import fixtures
from gameplay_pack_fixture import gameplay_pack
from links import scroll_images


def replacement(root, model, source):
    manifest = gameplay_pack(root)
    manifest["requires"].append("membership-fee-v1")
    manifest["dependencies"] = {"hacker-elite": model["version"]}
    behavior = copy.deepcopy(model["behaviors"]["world.membership-fee"])
    behavior["script"] = "scripts/flow.lua"
    manifest["behaviors"] = {"fee": behavior}
    manifest["replacements"] = {"hacker-elite:world.membership-fee": "fee"}
    write_json(root / "manifest.json", manifest)
    (root / behavior["script"]).write_text(source, encoding="utf-8")


def fee_rule(finish, amount=125, cadence=19):
    return f"""
local month = 30 * 86400
local text = "hacker-elite:membership-fee."
return {{
  next_deadline = function(date, initial)
    if initial then return date - date % month + month + 3661 end
    return date + month + {cadence}
  end,
  collect = function(count)
    for actor = 1, count do
      if host.rank(actor) > 0 then
        host.charge(actor, {amount}, text .. "receipt", text .. "sender", text .. "subject", text .. "body")
      end
    end
    {finish}
  end,
}}
"""


if __name__ == "__main__":
    binary, icu, base = (Path(arg).resolve() for arg in sys.argv[1:])
    font = Path(__file__).resolve().parent / "fixtures/calendar-fallback.ttf"
    with tempfile.TemporaryDirectory(prefix="he membership fee é ") as directory:
        root = Path(directory)
        fixtures(root, base)
        scroll_images(root)
        model = json.loads((base / "manifest.json").read_text())
        replacement(root / "membership-custom", model, fee_rule("return nil"))
        replacement(root / "membership-compat", model, fee_rule("return nil", amount=300, cadence=0))
        default = (base / model["behaviors"]["world.membership-fee"]["script"]).read_text(encoding="utf-8")
        notice = 'host.notice(actor, fee, text .. "sender", text .. "subject", text .. "body")'
        replacement(root / "membership-split-error", model, default.replace(notice, notice + "\n      " + notice))
        replacement(root / "membership-error", model, fee_rule('error("private membership fixture failure")'))
        catalog = json.loads((base / "locales/en.json").read_text())["messages"]
        translations = {
            "membership-fee.subject": "Localized monthly membership fee",
            "membership-fee.receipt": "Localized membership receipt",
            "membership-fee.body": replace_text(catalog["membership-fee.body"],
                                                "Localized " + catalog["membership-fee.body"]["text"]),
        }
        manifest, _ = translation_fixture(root / "membership-translation", namespace="hacker-elite",
                                          locale="en", messages=translations, replaces=list(translations))
        manifest["requires"].append("messageformat-v1")
        manifest["dependencies"]["hacker-elite"] = model["version"]
        write_json(root / "membership-translation/manifest.json", manifest)
        command = [str(binary), str(root), str(icu), str(base), str(font), "--membership"]
        for mode in ("live", "resume"):
            run = subprocess.run([*command, mode], capture_output=True, text=True, timeout=100)
            assert "private membership fixture failure" not in run.stdout + run.stderr
            if run.returncode:
                raise RuntimeError(run.stderr)
        for name in ("fee-default", "fee-custom"):
            records = [json.loads(path.read_bytes()[8:-4]) for path in (root / name).glob("Agent.state[01]")]
            wire = max(records, key=lambda record: record["state"]["generation"])
            assert wire["version"] == 148
            queue = wire["state"]["world_schedule"]
            assert sum(e["kind"] == "pack-stateless" and
                       e.get("pack") == {"owner": "hacker-elite", "name": "membership-fee", "payload": ""}
                       for e in queue["events"]) == 1
            assert all(e["kind"] != "membership-fee" for e in queue["events"])
        print("Default and custom membership fees, exact account scope, two due boundaries, rollback and restored mail passed")
