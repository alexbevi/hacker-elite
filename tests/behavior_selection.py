# SPDX-License-Identifier: GPL-3.0-or-later

import copy
import hashlib
import json
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest

from behavior_fixture import OWNER, CUSTOM, behavior_fixture, behavior_pack
from catalog_fixture import catalog_fixture, message, write_json


class BehaviorSelection(unittest.TestCase):
    def setUp(self):
        temporary = tempfile.TemporaryDirectory(prefix="hacker élite behavior ")
        self.addCleanup(temporary.cleanup)
        self.root = Path(temporary.name)
        self.owner, self.custom = behavior_fixture(self.root)
        self.directories = [self.root / "owner", self.root / "custom"]

    def invoke(self, mode=None, directories=None):
        return subprocess.run(
            [
                PROBE,
                *(mode or ["--selection"]),
                *map(str, self.directories if directories is None else directories),
            ],
            cwd=self.root,
            capture_output=True,
            encoding="utf-8",
            timeout=30,
        )

    def selected(self, **kwargs):
        result = self.invoke(**kwargs)
        self.assertEqual(result.returncode, 0, result.stderr)
        return json.loads(result.stdout)

    def rejected(self, message, **kwargs):
        result = self.invoke(**kwargs)
        self.assertEqual(result.returncode, 1, result.stdout)
        self.assertIn(message, result.stderr)
        return result.stderr

    def call(self, target=OWNER, operation="start", values=None):
        arguments = self.root / "arguments.json"
        write_json(
            arguments,
            values if values is not None else [{"kind": "integer", "value": 41}],
        )
        return ["--invoke", target, operation, str(arguments)]

    def test_short_pack_ids_resolve_and_replace_qualified_behaviors(self):
        base = self.root / "base"
        custom = self.root / "custom-rate"
        target = "hacker-elite:sample.flow"
        behavior_pack(base, "hacker-elite")
        behavior_pack(custom, "custom-rate", "return {run=function(x) return x - 1 end}", target)
        result = self.selected(mode=self.call(target), directories=[custom, base])
        self.assertEqual((result["value"], result["provider"]), (40, "custom-rate:sample.flow"))

    def test_default_custom_dispatch_order_and_canonical_hash(self):
        default = self.selected(mode=self.call(), directories=self.directories[:1])
        self.assertEqual((default["value"], default["provider"]), (42, OWNER))
        replaced = self.selected(mode=self.call())
        self.assertEqual((replaced["value"], replaced["provider"]), (51, CUSTOM))
        selection = self.selected()
        self.assertEqual(selection, self.selected(directories=self.directories[::-1]))
        self.assertEqual(selection["providers"], {OWNER: CUSTOM, CUSTOM: CUSTOM})
        canonical = json.dumps(
            selection["record"],
            ensure_ascii=False,
            sort_keys=True,
            separators=(",", ":"),
        )
        self.assertEqual(
            selection["sha256"], hashlib.sha256(canonical.encode()).hexdigest()
        )
        self.assertEqual(replaced["selection_sha256"], selection["sha256"])
        self.assertEqual(
            selection["record"]["packs"]["org.example.custom"]["dependencies"],
            ["org.example.flow"],
        )

    def declare_view(self):
        self.owner["requires"].append("views-v1")
        self.owner["views"] = {"guide": {"script": "scripts/guide.lua"}}
        write_json(self.root / "owner/manifest.json", self.owner)
        script = self.root / "owner/scripts/guide.lua"
        script.write_text('error("discovery ran a view")')
        return script

    def new_view_pack(self, name, target="org.example.flow:guide"):
        directory = self.root / name
        directory.mkdir()
        manifest = {
            "format_version": 1,
            "requires": ["catalogs-v1", "views-v1"],
            "id": name,
            "version": "1.0.0",
            "title": name,
            "default_locale": None,
            "catalogs": {},
            "dependencies": {target.split(":")[0]: "1.0.0"},
            "script_api": 1,
            "lua": "5.5",
            "views": {"panel": {"script": "view.lua", "replaces": target}},
            "provenance": self.owner["provenance"],
        }
        write_json(directory / "manifest.json", manifest)
        (directory / "view.lua").write_text("return {}")
        return directory

    def test_view_selection_preserves_gameplay(self):
        before = self.selected()
        script = self.declare_view()
        target = "org.example.flow:guide"
        default = self.selected()
        self.assertEqual(default["views"], {target: target})
        self.assertEqual(default["sha256"], before["sha256"])
        script.write_text("return {}")
        self.assertEqual(default, self.selected())
        replacement = self.new_view_pack("custom-ui")
        self.directories.append(replacement)
        selected = self.selected()
        self.assertEqual(selected, self.selected(directories=self.directories[::-1]))
        self.assertEqual(selected["views"][target], "custom-ui:panel")
        for key in ("record", "providers", "sha256"):
            self.assertEqual(selected[key], before[key])
        self.rejected("unknown behavior", mode=self.call(target))

    def test_pack_entry_uses_view_selection_and_stays_out_of_gameplay(self):
        manifest = self.root / "owner/manifest.json"
        before = self.selected()
        self.owner["entry"] = {"script": "scripts/main.lua"}
        write_json(manifest, self.owner)
        self.rejected("entry requires views-v1")
        self.declare_view()
        entry = self.root / "owner/scripts/main.lua"
        entry.write_text('error("discovery ran the entry")')
        target = "org.example.flow:entry"
        selected = self.selected()
        self.assertEqual(selected["views"][target], target)
        self.assertEqual(selected["sha256"], before["sha256"])
        entry.write_text("return {}")
        self.assertEqual(selected, self.selected())
        self.directories.append(self.new_view_pack("custom-ui", target))
        self.assertEqual(self.selected()["views"][target], "custom-ui:panel")
        self.owner["views"]["entry"] = self.owner["entry"]
        write_json(manifest, self.owner)
        self.rejected("entry conflicts")

    def test_private_view_modules_do_not_change_gameplay(self):
        manifest = self.root / "owner/manifest.json"
        self.declare_view()
        before = self.selected()
        self.owner["views"]["guide"]["imports"] = ["layout"]
        self.owner["view_modules"] = {"layout": {"script": "scripts/layout.lua"}}
        write_json(manifest, self.owner)
        script = self.root / "owner/scripts/layout.lua"
        for source in ['error("module ran during discovery")', "return {x=42}"]:
            script.write_text(source)
            self.assertEqual(before, self.selected())
        replacement = self.new_view_pack("custom-ui")
        path = replacement / "manifest.json"
        provider = json.loads(path.read_text())
        provider["views"]["panel"]["imports"] = ["layout"]
        write_json(path, provider)
        self.rejected("unknown view module 'layout'", directories=[*self.directories, replacement])
        script.write_bytes(b"\x1bLua")
        self.rejected("Lua source")

    def test_view_import_graph_is_bounded_and_pack_local(self):
        manifest = self.root / "owner/manifest.json"
        self.declare_view()
        guide = self.owner["views"]["guide"]
        modules = self.owner["view_modules"] = {}
        for name in ["layout", "metrics"]:
            modules[name] = {"script": f"scripts/{name}.lua"}
            (self.root / "owner" / modules[name]["script"]).write_text("return {}")
        for imports, reason in [
            (["missing"], "unknown view module"),
            (["custom:layout"], "invalid local view import"),
            (["layout", "layout"], "duplicate view import"),
            (["layout"] * 17, "at most 16"),
            ("layout", "at most 16"),
        ]:
            guide["imports"] = imports
            write_json(manifest, self.owner)
            self.rejected(reason)
        guide["imports"] = []
        modules["layout"]["imports"] = ["metrics"]
        modules["metrics"]["imports"] = ["layout"]
        write_json(manifest, self.owner)
        self.rejected("cyclic view import")
        modules["metrics"] = {"script": guide["script"]}
        write_json(manifest, self.owner)
        self.rejected("another file role")
        self.owner["view_modules"] = {f"m{i}": {} for i in range(65)}
        write_json(manifest, self.owner)
        self.rejected("at most 64")

    def test_private_behavior_modules_follow_selected_provider_and_change_gameplay(self):
        root = self.directories[1]
        before = self.selected()["sha256"]
        self.custom["behavior_modules"] = {
            "left": {"script": "scripts/left.lua", "imports": ["counter"]},
            "right": {"script": "scripts/right.lua", "imports": ["counter"]},
            "counter": {"script": "scripts/counter.lua"},
            "unused": {"script": "scripts/unused.lua"},
        }
        self.custom["behaviors"]["sample.flow"]["imports"] = ["left", "right"]
        write_json(root / "manifest.json", self.custom)
        for branch in ("left", "right"):
            (root / f"scripts/{branch}.lua").write_text("return (...).counter")
        (root / "scripts/flow.lua").write_text("""
local imports = ...
assert(imports.counter == nil)
return {run = function(x) return x + imports.left.next() + imports.right.next() end}
""")
        (root / "scripts/counter.lua").write_text("""
assert(select("#", ...) == 0)
assert(require == nil and package == nil and io == nil and os == nil)
local count = 0
return {next = function() count = count + 1; return count end}
""")
        unused = root / "scripts/unused.lua"
        unused.write_text('error("discovery ran an unused module")')
        selected = self.selected()
        self.assertNotEqual(before, selected["sha256"])
        self.assertEqual(selected, self.selected(directories=self.directories[::-1]))
        result = self.selected(mode=self.call())
        self.assertEqual((result["value"], result["provider"]), (44, CUSTOM))

        unused.write_text("return {}")
        self.assertEqual(self.selected()["sha256"], selected["sha256"])
        counter = root / "scripts/counter.lua"
        counter.write_text(counter.read_text().replace("local count = 0", "local count = 10"))
        self.assertNotEqual(self.selected()["sha256"], selected["sha256"])
        self.assertEqual(self.selected(mode=self.call())["value"], 64)

        counter.write_text("return 42")
        message = self.rejected("must return one exports table", mode=self.call())
        self.assertIn("scripts/counter.lua", message)
        self.assertIn(CUSTOM, message)

    def test_behavior_imports_stay_in_their_scope(self):
        self.declare_view()
        owner = self.directories[0]
        for name in ("helper", "layout"):
            (owner / f"scripts/{name}.lua").write_text("return {}")
        self.owner["behavior_modules"] = {"helper": {"script": "scripts/helper.lua"}}
        self.owner["view_modules"] = {"layout": {"script": "scripts/layout.lua"}}
        for imports, reason in [
            (["layout"], "unknown behavior module 'layout'"),
            (["org.example.flow:helper"], "invalid local behavior import"),
            (["helper", "helper"], "duplicate behavior import"),
            (["helper"] * 17, "at most 16 behavior imports"),
        ]:
            self.owner["behaviors"]["sample.flow"]["imports"] = imports
            write_json(owner / "manifest.json", self.owner)
            self.rejected(reason)

        self.owner["behaviors"]["sample.flow"]["imports"] = ["helper"]
        self.owner["behavior_modules"]["helper"]["imports"] = ["helper"]
        write_json(owner / "manifest.json", self.owner)
        self.rejected("cyclic behavior import")

        del self.owner["behavior_modules"]["helper"]["imports"]
        self.owner["views"]["guide"]["imports"] = ["helper"]
        write_json(owner / "manifest.json", self.owner)
        self.rejected("unknown view module 'helper'")

        self.owner["views"]["guide"].pop("imports")
        write_json(owner / "manifest.json", self.owner)
        self.custom["behaviors"]["sample.flow"]["imports"] = ["helper"]
        write_json(self.directories[1] / "manifest.json", self.custom)
        self.rejected("unknown behavior module 'helper'")

    def test_view_replacements_require_a_unique_direct_target(self):
        self.declare_view()
        self.directories.append(self.new_view_pack("first"))
        for name, target, reason in [
            ("second", "org.example.flow:guide", "Competing view providers"),
            ("chain", "first:panel", "replacement chain"),
            ("wrong-role", OWNER, "Unknown view"),
        ]:
            directory = self.new_view_pack(name, target)
            self.rejected(reason, directories=[*self.directories, directory])
        manifest = json.loads((self.root / "first/manifest.json").read_text())
        manifest["dependencies"] = {}
        write_json(self.root / "first/manifest.json", manifest)
        self.rejected("must target a direct dependency")

    def test_view_sources_respect_pack_and_role_boundaries(self):
        script = self.declare_view()
        for data in (b"", b"\x1bLua", b"invalid\0source", b"\xff"):
            script.write_bytes(data)
            self.rejected("Lua source")
        for path, reason in [("scripts/flow.lua", "another file role"), ("../custom/scripts/flow.lua", "path")]:
            self.owner["views"]["guide"]["script"] = path
            write_json(self.root / "owner/manifest.json", self.owner)
            self.rejected(reason)

    def test_missions_are_qualified_and_change_gameplay_identity(self):
        self.custom["replacements"] = {}
        write_json(self.root / "custom/manifest.json", self.custom)
        baseline = self.selected()
        self.assertNotIn("missions", baseline["record"])
        for folder, manifest in zip(self.directories, (self.owner, self.custom)):
            manifest["requires"].append("mission-contributions-v1")
            manifest["missions"] = {"survey": "sample.flow"}
            write_json(folder / "manifest.json", manifest)
        selection = self.selected()
        self.assertEqual(selection, self.selected(directories=self.directories[::-1]))
        self.assertEqual(selection["missions"], {
            "org.example.custom:survey": CUSTOM,
            "org.example.flow:survey": OWNER,
        })
        self.assertEqual(selection["providers"], baseline["providers"])
        self.assertNotEqual(selection["sha256"], baseline["sha256"])
        self.owner["missions"]["relay"] = self.owner["missions"].pop("survey")
        write_json(self.root / "owner/manifest.json", self.owner)
        renamed = self.selected()
        self.assertNotEqual(renamed["record"]["packs"]["org.example.flow"]["sha256"],
                            selection["record"]["packs"]["org.example.flow"]["sha256"])

    def test_mission_declarations_reject_unknown_and_duplicate_entries(self):
        path = self.root / "custom/manifest.json"
        self.custom["missions"] = {"survey": "sample.flow"}
        write_json(path, self.custom)
        self.rejected("mission-contributions-v1")
        self.custom["requires"].append("mission-contributions-v1")
        self.custom["missions"]["survey"] = "missing"
        write_json(path, self.custom)
        self.rejected("unknown local mission behavior")
        self.custom["missions"]["survey"] = "sample.flow"
        raw = json.dumps(self.custom).replace(
            '"survey": "sample.flow"', '"survey": "sample.flow", "survey": "sample.flow"'
        )
        path.write_text(raw, encoding="utf-8")
        self.rejected("duplicate JSON key 'survey'")

    def test_optional_exports_preserve_legacy_providers_without_fallback(self):
        self.owner["requires"].append("optional-exports-v1")
        exports = self.owner["behaviors"]["sample.flow"]["exports"]
        exports["keep"] = {
            "function": "keep", "arguments": [], "result": "boolean", "optional": True
        }
        write_json(self.root / "owner/manifest.json", self.owner)
        (self.root / "owner/scripts/flow.lua").write_bytes(
            b"return {run=function(x) return x+1 end, keep=function() return true end}"
        )
        self.assertTrue(self.selected(
            mode=self.call(operation="keep", values=[]), directories=self.directories[:1]
        )["value"])
        self.assertEqual(self.selected(mode=self.call())["value"], 51)
        self.rejected("undeclared operation", mode=self.call(operation="keep", values=[]))

        custom_exports = self.custom["behaviors"]["sample.flow"]["exports"]
        custom_exports["keep"] = {"function": "keep", "arguments": [], "result": "boolean"}
        write_json(self.root / "custom/manifest.json", self.custom)
        self.rejected("declared export", mode=self.call())
        (self.root / "custom/scripts/flow.lua").write_bytes(
            b"return {run=function(x) return x+10 end, keep=function() return false end}"
        )
        self.assertFalse(self.selected(mode=self.call(operation="keep", values=[]))["value"])
        custom_exports["keep"]["result"] = "integer"
        write_json(self.root / "custom/manifest.json", self.custom)
        self.rejected("incompatible public contract")
        custom_exports["keep"]["result"] = "boolean"
        del custom_exports["start"]
        write_json(self.root / "custom/manifest.json", self.custom)
        self.rejected("incompatible public contract")

    def test_optional_marker_validation_and_canonical_default(self):
        operation = self.owner["behaviors"]["sample.flow"]["exports"]["start"]
        operation["optional"] = True
        write_json(self.root / "owner/manifest.json", self.owner)
        self.rejected("optional requires optional-exports-v1")
        self.owner["requires"].append("optional-exports-v1")
        operation["optional"] = 1
        write_json(self.root / "owner/manifest.json", self.owner)
        self.rejected("optional must be boolean")
        del operation["optional"]
        write_json(self.root / "owner/manifest.json", self.owner)
        original = self.selected()["sha256"]
        operation["optional"] = False
        write_json(self.root / "owner/manifest.json", self.owner)
        self.assertEqual(self.selected()["sha256"], original)
        operation["optional"] = True
        write_json(self.root / "owner/manifest.json", self.owner)
        self.assertNotEqual(self.selected()["sha256"], original)

    def test_catalog_metadata_translation_and_release_invariance(self):
        original = self.selected()["sha256"]
        self.owner.update(version="2.0.0", title="New display metadata é")
        self.custom["dependencies"]["org.example.flow"] = "2.0.0"
        write_json(self.root / "owner/manifest.json", self.owner)
        write_json(self.root / "custom/manifest.json", self.custom)
        catalog = json.loads(
            (self.root / "owner/locales/en.json").read_text(encoding="utf-8")
        )
        catalog["messages"]["sample.text"]["text"] = "Changed English"
        write_json(self.root / "owner/locales/en.json", catalog)
        extra = self.root / "catalog"
        manifest, _, _ = catalog_fixture(extra)
        manifest["requires"].append("translations-v1")
        manifest["dependencies"] = {"org.example.flow": "2.0.0"}
        manifest["translations"] = [
            {
                "namespace": "org.example.flow",
                "locale": "fr",
                "path": "locales/owner-fr.json",
                "replaces": [],
            }
        ]
        write_json(extra / "manifest.json", manifest)
        write_json(
            extra / "locales/owner-fr.json",
            {
                "format_version": 1,
                "locale": "fr",
                "messages": {"sample.text": message("Texte traduit")},
            },
        )
        self.assertEqual(
            self.selected(directories=[extra, *self.directories])["sha256"], original
        )
        self.assertEqual(self.selected()["sha256"], original)

    def test_gameplay_edges_code_and_provider_changes_affect_identity(self):
        extra = self.root / "extra"
        behavior_pack(extra, "org.example.extra")
        directories = [*self.directories, extra]
        original = self.selected(directories=directories)["sha256"]
        self.owner["dependencies"]["org.example.extra"] = "1.0.0"
        write_json(self.root / "owner/manifest.json", self.owner)
        self.assertNotEqual(self.selected(directories=directories)["sha256"], original)
        self.owner["dependencies"] = {}
        write_json(self.root / "owner/manifest.json", self.owner)
        source = self.root / "custom/scripts/flow.lua"
        source.write_bytes(source.read_bytes() + b"\n-- revised\n")
        self.assertNotEqual(self.selected(directories=directories)["sha256"], original)
        self.assertNotEqual(
            self.selected(directories=self.directories[:1])["sha256"], original
        )
        # Discovery/resolution never executes an enabled source, even an unbounded initializer.
        source.write_bytes(b"while true do end")
        self.selected()

    def test_unknown_targets_contracts_competition_and_chains(self):
        original = copy.deepcopy(self.custom)
        for change in [
            lambda m: m["behaviors"]["sample.flow"]["exports"]["start"].update(
                result="number"
            ),
            lambda m: m["behaviors"]["sample.flow"]["exports"]["start"].update(
                arguments=["number"]
            ),
            lambda m: m["behaviors"]["sample.flow"]["exports"].update(
                extra={"function": "run", "arguments": [], "result": "nil"}
            ),
        ]:
            manifest = copy.deepcopy(original)
            change(manifest)
            write_json(self.root / "custom/manifest.json", manifest)
            self.rejected("incompatible public contract")
        manifest = copy.deepcopy(original)
        manifest["replacements"] = {"org.example.flow:absent": "sample.flow"}
        write_json(self.root / "custom/manifest.json", manifest)
        self.rejected("unknown behavior")
        write_json(self.root / "custom/manifest.json", original)
        extra = self.root / "extra"
        manifest = behavior_pack(extra, "org.example.extra", replaces=OWNER)
        self.rejected("competing providers", directories=[extra, *self.directories])
        manifest["dependencies"] = {"org.example.custom": "1.0.0"}
        manifest["replacements"] = {CUSTOM: "sample.flow"}
        write_json(extra / "manifest.json", manifest)
        diagnostic = self.rejected(
            "replacement chain", directories=[extra, *self.directories]
        )
        self.assertIn(OWNER, diagnostic)
        self.assertIn(CUSTOM, diagnostic)

    def test_dependency_validation_and_unknown_behavior(self):
        self.rejected("missing dependency", directories=self.directories[1:])
        self.rejected(
            "duplicate pack id", directories=[*self.directories, self.directories[0]]
        )
        self.custom["dependencies"]["org.example.flow"] = "9.0.0"
        write_json(self.root / "custom/manifest.json", self.custom)
        self.rejected("version")
        self.custom["dependencies"]["org.example.flow"] = "1.0.0"
        self.owner["dependencies"] = {"org.example.custom": "1.0.0"}
        write_json(self.root / "custom/manifest.json", self.custom)
        write_json(self.root / "owner/manifest.json", self.owner)
        self.rejected("dependency cycle")
        self.owner["dependencies"] = {}
        write_json(self.root / "owner/manifest.json", self.owner)
        self.rejected(
            "unknown behavior", mode=self.call(target="org.example.flow:absent")
        )

    def test_activation_and_invocation_errors_never_fall_back(self):
        for source, expected in [
            ("return {run=1}", "declared export"),
            ("syntax error(", "activation"),
            ("while true do end", "instruction limit"),
            ("return {run=function(x) error('custom failure') end}", "custom failure"),
            ("return {run=function(x) return 'wrong' end}", "wrong result kind"),
        ]:
            (self.root / "custom/scripts/flow.lua").write_bytes(source.encode())
            diagnostic = self.rejected(expected, mode=self.call())
            self.assertIn(CUSTOM, diagnostic)
            self.assertIn("scripts/flow.lua", diagnostic)
        (self.root / "custom/scripts/flow.lua").write_bytes(
            b"return {run=function(x) return x+10 end, extra=function() return nil end}"
        )
        self.rejected("undeclared operation", mode=self.call(operation="extra"))
        self.rejected("wrong argument count", mode=self.call(values=[]))
        self.rejected(
            "wrong argument kind",
            mode=self.call(values=[{"kind": "number", "value": 41.0}]),
        )
        # Lua names may differ while the public signature stays identical.
        self.custom["behaviors"]["sample.flow"]["exports"]["start"]["function"] = (
            "other"
        )
        write_json(self.root / "custom/manifest.json", self.custom)
        (self.root / "custom/scripts/flow.lua").write_bytes(
            b"return {other=function(x) return x+10 end}"
        )
        self.assertEqual(self.selected(mode=self.call())["value"], 51)


if __name__ == "__main__":
    PROBE = str(Path(sys.argv.pop(1)).resolve())
    if sys.argv[1:2] == ["--lifecycle"]:
        executable = Path(sys.argv[2]).resolve()
        with tempfile.TemporaryDirectory(
            prefix="hacker élite behavior owners "
        ) as temporary:
            root = Path(temporary)
            behavior_fixture(root)
            behavior_pack(
                root / "bad",
                "org.example.custom",
                "return {run=function(x) return 'wrong' end}",
                OWNER,
            )
            missing = behavior_pack(
                root / "missing",
                "org.example.custom",
                "return {run=function(x) return x end}",
                OWNER,
            )
            missing["behaviors"]["sample.flow"]["exports"]["start"]["function"] = (
                "absent"
            )
            write_json(root / "missing/manifest.json", missing)
            behavior_pack(
                root / "init",
                "org.example.custom",
                "host.notice(); return {run=function(x) return x end}",
                OWNER,
            )
            subprocess.run([str(executable), str(root)], check=True, timeout=30)
    else:
        unittest.main()
