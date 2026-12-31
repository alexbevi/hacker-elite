-- SPDX-License-Identifier: GPL-3.0-or-later

local function bind(owner, name)
  local original = owner == "hacker-elite" and name == "company-growth"
  if original or host.has_feature("company-growth-v1") then
    host.bind("company-growth", original)
  end
  return nil
end

return {bind = bind}
