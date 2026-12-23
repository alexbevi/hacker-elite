# SPDX-License-Identifier: GPL-3.0-or-later
"""Canonical initialized accounts, selected role observations and reset publication."""
import copy
import json
from pathlib import Path
import subprocess
import sys
import tempfile

from catalog_fixture import write_json
from gameplay_pack_fixture import behavior_script, gameplay_pack


def providers(root, base):
    model = json.loads((base / 'manifest.json').read_text())
    authentication = behavior_script(base, 'world.authentication').read_text()
    security = behavior_script(base, 'world.security').read_text()
    sources = {
        'module-error': ('world.initialized-computers', 'initialized-computers-v3', 'error("Retired initializer must stay inactive")'),
        'connection-roles': ('world.authentication', 'world-authentication-v10', authentication.replace(
            'if not running then return "offline" end',
            'if host.initialized_known() and host.computer_role() == "uplink-internal" then return "private" end\n        if not running then return "offline" end', 1)),
        'auth-roles': ('world.authentication', 'world-authentication-v10', authentication.replace(
            'local threshold\n', '''local threshold
        if host.initialized_known() and host.computer_role() == "uplink-internal" then
            return operation == "records.read" and security <= 5
        end
''')),
        'security-roles': ('world.security', 'world-security-v10', security.replace(
            'host.trace_speed(), host.trace_action())',
            'host.trace_speed() + (host.initialized_known() and host.computer_role() == "uplink-internal" and 11 or 0), host.trace_action())', 1)),
        'reset-roles': ('world.security-reset', 'security-reset-v3', '''return {
change_codes=function(i)return nil end,
 check=function(i)return nil end,
 sweep=function()
  local seen={}
  for i=0,host.computer_count()-1 do
   local role=host.computer_role(i)
   if role~="" then seen[role]=true end
   if role=="uplink-internal" then host.enable_all(i) end
  end
  for _,role in ipairs({"gateway","internic","uplink-public","uplink-internal","uplink-test","player-bank"}) do
   if not seen[role] then error("Missing canonical initialized role") end
  end
  return nil
 end,
 disconnect=function(cursor) return nil end,
 next_deadline=function(date,initial) return initial and date or date+28800 end
}'''),
    }
    for name, (target, feature, source) in sources.items():
        folder = root / name
        manifest = gameplay_pack(folder)
        manifest['dependencies'] = {'org.hackerelite.base': model['version']}
        manifest['requires'].append(feature)
        declaration = copy.deepcopy(model['behaviors'][target])
        declaration['script'] = 'scripts/flow.lua'
        manifest['behaviors'] = {'rule': declaration}
        manifest['replacements'] = {'org.hackerelite.base:' + target: 'rule'}
        write_json(folder / 'manifest.json', manifest)
        (folder / 'scripts/flow.lua').write_text(source)


if __name__ == '__main__':
    binary, data, base = (Path(x).resolve() for x in sys.argv[1:4])
    with tempfile.TemporaryDirectory(prefix='hacker élite initialized authority ') as temporary:
        root = Path(temporary)
        providers(root, base)
        command = [str(binary), str(data), str(base), str(root)]
        subprocess.run(command, check=True, timeout=120)
        before = {p.name: (p.read_bytes(), p.stat().st_mtime_ns) for p in (root / 'default').iterdir()}
        subprocess.run([*command, '--restart'], check=True, timeout=60)
        after = {p.name: (p.read_bytes(), p.stat().st_mtime_ns) for p in (root / 'default').iterdir()}
        assert before == after, 'Restoring initialized authority rewrote records'
