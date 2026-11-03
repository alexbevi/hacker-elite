# SPDX-License-Identifier: GPL-3.0-or-later

import json
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

from catalog_fixture import write_json
from public_server_about import fixtures as about_fixtures
from public_server_about import pack

FIXTURES = Path(__file__).parent / "fixtures"
PRESENT = 'host.present("org.example.about:title","org.example.about:subtitle","org.example.about:body","org.example.about:ok","org.example.about:tip","org.example.about:ok","org.example.about:tip")'


def membership_pack(root, source, feature=True):
    pack(root, source)
    path = root / "manifest.json"
    manifest = json.loads(path.read_text())
    manifest["requires"] = ["catalogs-v1", "behaviors-v1"] + (
        ["public-server-membership-v1"] if feature else []
    )
    manifest["behaviors"]["page"]["exports"]["activate"]["arguments"] = ["string"]
    manifest["replacements"] = {
        "org.hackerelite.base:onboarding.public-server-membership": "page"
    }
    write_json(path, manifest)


def fixtures(root):
    about_fixtures(root)
    variants = {
        "custom": "local count=0; return {start=function() "
        + PRESENT
        + '; return nil end,activate=function(action) count=count+1; if count==1 then host.show_message("org.example.about:title","org.example.about:reply") elseif action=="continue" then host.request_menu() else host.request_registration() end; return nil end}',
        "silent": "return {start=function() return nil end,activate=function(action) return nil end}",
        "module": "host.request_menu(); return {start=function() return nil end,activate=function(action) return nil end}",
        "missing-feature": "return {start=function() return nil end,activate=function(action) return nil end}",
        "failed-start": "return {start=function() "
        + PRESENT
        + '; error("discard") end,activate=function(action) return nil end}',
        "failed-action": "return {start=function() "
        + PRESENT
        + '; return nil end,activate=function(action) host.request_registration(); error("discard") end}',
        "start-request": "return {start=function() host.request_registration(); return nil end,activate=function(action) return nil end}",
        "re-present": "local count=0; return {start=function() "
        + PRESENT
        + "; return nil end,activate=function(action) count=count+1; if count==1 then "
        + PRESENT.replace("org.example.about:body", "org.example.about:reply")
        + "; else host.request_registration() end; return nil end}",
    }
    for name, body in {
        "foreign": PRESENT.replace("org.example.about:body", "org.other:body"),
        "layout": PRESENT.replace("org.example.about:body", "org.example.about:long"),
        "glyph": PRESENT.replace("org.example.about:body", "org.example.about:glyph"),
        "tooltip-glyph": PRESENT.replace(
            "org.example.about:tip", "org.example.about:glyph"
        ),
        "duplicate": PRESENT + "; host.request_menu()",
        "wrong-result": PRESENT + "; return true",
        "wrong-type": PRESENT.replace('"org.example.about:body"', "42"),
        "loop": PRESENT + "; while true do end",
        "forbidden": PRESENT + "; host.open_file()",
    }.items():
        ending = "" if name == "wrong-result" else "; return nil"
        variants[name] = (
            "return {start=function() "
            + body
            + ending
            + " end,activate=function(action) return nil end}"
        )
    for name, source in variants.items():
        membership_pack(
            root / ("membership-" + name), source, feature=name != "missing-feature"
        )


class MembershipWindow(unittest.TestCase):
    def test_unused_membership_module_does_not_execute(self):
        with tempfile.TemporaryDirectory(
            prefix="hacker élite membership app "
        ) as temporary:
            root = Path(temporary)
            fixtures(root)
            result = subprocess.run(
                [
                    APP,
                    "--smoke-test",
                    "--login",
                    "macos",
                    str(root),
                    DATA,
                    BASE,
                    "--pack",
                    str(root / "membership-module"),
                    "--fallback",
                    str(FIXTURES / "pseudo-fallback.ttf"),
                ],
                cwd=root,
                capture_output=True,
                encoding="utf-8",
                timeout=40,
                check=False,
            )
            self.assertEqual(result.returncode, 0, result.stderr)
            self.assertEqual(result.stderr, "")


if __name__ == "__main__":
    APP, DATA, BASE = (str(Path(value).resolve()) for value in sys.argv[1:4])
    if "--contract" in sys.argv[4:]:
        contract = str(Path(sys.argv[sys.argv.index("--contract") + 1]).resolve())
        with tempfile.TemporaryDirectory(
            prefix="hacker élite membership "
        ) as temporary:
            root = Path(temporary)
            fixtures(root)
            subprocess.run(
                [
                    contract,
                    str(root),
                    DATA,
                    BASE,
                    str(FIXTURES / "pseudo-fallback.ttf"),
                ],
                cwd=root,
                timeout=90,
                check=True,
            )
    else:
        unittest.main(argv=[sys.argv[0]])
