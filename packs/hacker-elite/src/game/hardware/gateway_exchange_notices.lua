-- SPDX-License-Identifier: GPL-3.0-or-later

local catalog = "hacker-elite:gateway.exchange."

local function recipe(stage)
  return catalog .. "sender", catalog .. stage .. ".subject", catalog .. stage .. ".body"
end

return {recipe = recipe}
