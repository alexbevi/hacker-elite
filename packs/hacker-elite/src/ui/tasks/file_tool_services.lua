-- SPDX-License-Identifier: GPL-3.0-or-later

local function empty()
  return ""
end

local function compose()
  host.services("file-tool", "file-tools")
  host.prepare_input("file-tools")
  return "services"
end

return {open = empty, handle = empty, compose = compose}
