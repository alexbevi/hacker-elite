-- SPDX-License-Identifier: GPL-3.0-or-later

local function empty()
  return ""
end

local function compose()
  host.editor_command("type", "cycle-type")
  host.editor_command("submit", "submit")
  return "editor-commands"
end

return {open = empty, handle = empty, compose = compose}
