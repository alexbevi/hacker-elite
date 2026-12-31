-- SPDX-License-Identifier: GPL-3.0-or-later

local window = (...).file_tool_window

local function empty()
  return ""
end

local function compose()
  window.editor_ids()
  return "editor-ids"
end

return {open = empty, handle = empty, compose = compose}
