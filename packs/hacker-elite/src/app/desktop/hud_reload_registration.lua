-- SPDX-License-Identifier: GPL-3.0-or-later
local targets = {
  quicksaves = "quicksaves",
  ["hud.cpu"] = "cpu",
  ["hud.header"] = "header",
  ["hud.toolbar"] = "toolbar",
  ["hud.notifications"] = "notices",
  ["compact-map"] = "compact-map",
}

local function register(...)
  for _, owner in ipairs({...}) do
    local target = targets[owner]
    if target then host.register(owner, target) end
  end
  return nil
end

return {register = register}
