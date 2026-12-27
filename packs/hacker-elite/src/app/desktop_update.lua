-- SPDX-License-Identifier: GPL-3.0-or-later

local refresh_while_paused = {
  ["connection-analysis"] = true,
  notification = true,
  composer = true,
}

local function update(running, expanded, layout, remote_first)
  host.hud()
  if expanded then
    host.expanded_map()
  elseif not layout then
    host.compact_map()
  end
  host.launcher()
  local form = host.active_local_form()
  if form == "inspection" or (running and form == "finance") then
    host.update_local_form()
  end
  host.gateway_layout()
  if refresh_while_paused[form] or (running and form == "memory") then
    host.update_local_form()
  end
  if running then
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
  if form == "registered" then
    host.update_local_form()
  end
  return "updated"
end

return { update = update }
