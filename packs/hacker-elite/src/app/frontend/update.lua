-- SPDX-License-Identifier: GPL-3.0-or-later

local order = table.concat({
  "startup",
  "clock",
  "screen",
  "music",
  "autosave",
  "preferences",
}, " ")

local function update()
  return order
end

return { update = update }
