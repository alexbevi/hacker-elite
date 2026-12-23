# SPDX-License-Identifier: GPL-3.0-or-later
"""Dedicated file-server entry, preflight rollback and live bidirectional copying."""
import copy
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile
from catalog_fixture import message, write_json
from catalog_selection_fixture import translation_fixture
from desktop import fixtures
from gameplay_pack_fixture import behavior_script, gameplay_pack
from ordinary_target import variants
from tiff_probe import tiff


def replacements(root,base):
    model=json.loads((base/"manifest.json").read_text())
    for name,target,feature,source in [
        ("denied","world.authentication","world-authentication-v10",behavior_script(base, "world.authentication").read_text().replace(
            'if role == "file-server" then return operation == "files.list" end','if role == "file-server" then return false end')),
        ("custom-log","world.access-logs","access-logs-v5",behavior_script(base, "world.access-logs").read_text().replace(
            'host.route_address(last - 1), 1, 0, host.file_server_text()','host.route_address(last - 1), 42, 0, host.file_server_text()')),
        ("log-error","world.access-logs","access-logs-v5",behavior_script(base, "world.access-logs").read_text().replace(
            'file_server = file_server,','file_server = function() file_server();error("delivery-private-log") end,')),
    ]:
        folder=root/("delivery-"+name);manifest=gameplay_pack(folder)
        manifest["id"]="org.example.delivery";manifest["dependencies"]={"org.hackerelite.base":model["version"]}
        manifest["requires"].append(feature);rule=copy.deepcopy(model["behaviors"][target]);rule["script"]="scripts/flow.lua"
        if target=="world.access-logs":
            rule["exports"].pop("console")
            rule["exports"].pop("file_row")
        manifest["behaviors"]={"rule":rule};manifest["replacements"]={"org.hackerelite.base:"+target:"rule"}
        write_json(folder/"manifest.json",manifest);(folder/"scripts/flow.lua").write_text(source)
    manifest,_=translation_fixture(root/"delivery-bad-files",namespace="org.hackerelite.base",locale="en",
        messages={"remote.files.header.filename":message("bad\nheader")},replaces=["remote.files.header.filename"])
    manifest["dependencies"]["org.hackerelite.base"]=model["version"];write_json(root/"delivery-bad-files/manifest.json",manifest)


if __name__=="__main__":
    binary,data,base=map(lambda p:Path(p).resolve(),sys.argv[1:4])
    repository=Path(__file__).resolve().parent.parent
    with tempfile.TemporaryDirectory(prefix="hacker élite delivery server ") as directory:
        outputs=[]
        for index,flags in enumerate([[],["--logging"]]):
            root=Path(directory)/str(index);root.mkdir();fixtures(root,base);variants(root,base);replacements(root,base)
            for name,w,h in [("userid",220,120),("proceed",80,15),("proceed_h",80,15),("proceed_c",80,15)]:
                (root/f"graphics/{name}.tif").write_bytes(tiff(w,h,3,bytes([30,60,90])*w*h))
            result=subprocess.run([str(binary),str(root),str(data),str(base),str(repository/"tests/fixtures/calendar-fallback.ttf"),*flags],
                text=True,capture_output=True,env=os.environ.copy(),timeout=240)
            assert result.returncode==0,result.stderr+result.stdout
            for value in ["delivery-private","tempuser","Accessed fileserver","User ["]:
                assert value not in result.stderr,result.stderr
            if flags:
                assert "Access logs committed event=file-server" in result.stderr,result.stderr
            else:assert not result.stderr,result.stderr
            outputs.append(result.stdout)
        assert outputs[0]==outputs[1],"Tracing changed the delivery-server journey"
        print(outputs[0],end="")
        print("Dedicated file-server entry, native no-return controls, ordered logs, default/custom rollback, transfers and restore passed")
