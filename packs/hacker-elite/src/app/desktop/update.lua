-- SPDX-License-Identifier: GPL-3.0-or-later

local function update(running, expanded, layout, remote_first)
  host.hud()
  if expanded then
    host.expanded_map()
  elseif not layout then
    host.compact_map()
  end
  host.launcher()
  local phase = host.local_form_update_phase()
  if phase == "before-layout" then
    host.update_local_form()
  end
  host.gateway_layout()
  if phase == "after-layout" or (running and phase == "after-layout-running") then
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
  host.bank_account()
  if phase == "after-remote" then
    host.update_local_form()
  end
  return "updated"
end

return { update = update }
