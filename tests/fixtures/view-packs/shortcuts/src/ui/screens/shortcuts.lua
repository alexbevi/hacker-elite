-- SPDX-License-Identifier: GPL-3.0-or-later
local imports = ...
local layout = imports.layout
assert(imports.metrics == nil and require == nil)
assert(layout.remote == imports.remote and not imports.remote.used)
imports.remote.used = true

local function open()
  return "shortcuts"
end

local function handle(state, action)
  if action == "return" then return state end
  if action == "read" then
    host.command("select", "news.read")
  elseif action == "forbidden" then
    host.command("select", "host.admin")
  else
    return ""
  end
  return state
end

local function compose()
  assert(host.permitted("news.read") and not host.permitted("host.admin"))
  layout.button("read", "news.label", 130)
  layout.button("forbidden", "admin.label", 170)
  return "form"
end

return { open = open, handle = handle, compose = compose }
