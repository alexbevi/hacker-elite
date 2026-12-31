-- SPDX-License-Identifier: GPL-3.0-or-later

local window = (...).file_tool_window

local function empty()
  return ""
end

local function compose(capability)
  window.control_ids(capability)
  return "control-ids"
end

return {open = empty, handle = empty, compose = compose}
