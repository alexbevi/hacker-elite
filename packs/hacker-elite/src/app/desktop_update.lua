-- SPDX-License-Identifier: GPL-3.0-or-later

local function update(running, expanded, layout, remote_first)
  host.hud()
  if expanded then
    host.expanded_map()
  elseif not layout then
    host.compact_map()
  end
  host.launcher()
  if running then
    host.finance()
  end
  host.inspection()
  host.notification_pane()
  host.composer()
  if running then
    host.memory()
    host.links()
  end
  host.public_form()
  if remote_first then
    host.remote()
  end
  host.lan()
  if not remote_first then
    host.remote()
  end
  if running then
    host.bank_account()
  end
  return "updated"
end

return { update = update }
