-- SPDX-License-Identifier: GPL-3.0-or-later

local catalog = "hacker-elite:gateway.exchange."

local function recipe(stage)
  return catalog .. "sender", catalog .. stage .. ".subject", catalog .. stage .. ".body"
end

local function ready(stage, send)
  stage()
  send()
end

return {recipe = recipe, ready = ready}
