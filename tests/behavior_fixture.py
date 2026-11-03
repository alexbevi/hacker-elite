# SPDX-License-Identifier: GPL-3.0-or-later

from gameplay_pack_fixture import gameplay_pack
from catalog_fixture import write_json

OWNER = "org.example.flow:sample.flow"
CUSTOM = "org.example.custom:sample.flow"


def behavior_pack(root, pack_id="org.example.flow", source=None, replaces=None):
    manifest = gameplay_pack(root)
    manifest["id"] = pack_id
    if source is not None:
        (root / "scripts/flow.lua").write_bytes(source.encode("utf-8"))
    if replaces:
        manifest["dependencies"] = {replaces.split(":")[0]: "1.0.0"}
        manifest["replacements"] = {replaces: "sample.flow"}
    write_json(root / "manifest.json", manifest)
    return manifest


def behavior_fixture(root):
    owner = behavior_pack(root / "owner")
    custom = behavior_pack(
        root / "custom",
        "org.example.custom",
        "local n=0; return {run=function(x) n=n+1; "
        "if host.notice then host.notice() end; return x+9+n end}",
        OWNER,
    )
    return owner, custom
