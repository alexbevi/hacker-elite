-- SPDX-License-Identifier: GPL-3.0-or-later

local operations = {
  faith = "apply-faith-tick",
  revelation = "check-revelation-reset",
}

local function handle(kind, world_pending, terminal)
  if world_pending or terminal then return "" end
  local operation = operations[kind]
  assert(operation, "Unknown campaign task kind")
  return operation
end

local function empty()
  return ""
end

return {open = empty, compose = empty, handle = handle}
