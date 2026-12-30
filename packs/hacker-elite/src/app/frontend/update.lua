-- SPDX-License-Identifier: GPL-3.0-or-later

local order = table.concat({
  "startup",
  "opening-clock",
  "session-clock",
  "screen",
  "music",
  "autosave",
  "preferences",
  "caret",
}, " ")

local function update()
  return order
end

return { update = update }
