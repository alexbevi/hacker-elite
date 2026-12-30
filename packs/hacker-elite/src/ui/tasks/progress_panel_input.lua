-- SPDX-License-Identifier: GPL-3.0-or-later

local definitions = (...).progress_panel_definitions

local function compose(program)
  local command = definitions.get(program).primary
  host.on_release("primary", command)
  host.on_release("close", "close")
  return "input"
end

local function empty()
  return ""
end

return {open = empty, compose = compose, handle = empty}
