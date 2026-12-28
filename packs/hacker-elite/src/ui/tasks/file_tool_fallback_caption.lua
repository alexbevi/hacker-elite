-- SPDX-License-Identifier: GPL-3.0-or-later

local function empty()
  return ""
end

local function handle(capability, recipe, immediate)
  host.caption_delay(immediate and 0 or 50)
  return "hacker-elite:" .. capability .. ".ui." .. recipe
end

return {open = empty, handle = handle, compose = empty}
