-- SPDX-License-Identifier: GPL-3.0-or-later

local priority = table.concat({
  "save", "clock", "task-diagnostic", "file", "logs", "console", "view", "mail", "task",
}, " ")

local function order()
  return priority
end

return {order = order}
