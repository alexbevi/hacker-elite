-- SPDX-License-Identifier: GPL-3.0-or-later
local adapters = (...).task_presenter_adapters

local function resolve(kind, requested)
  local adapter = requested == kind and adapters.for_kind(kind) or requested
  local capability = adapter == "gateway-device" and "gateway.device" or kind
  host.command(adapter, capability)
  return nil
end

return {resolve = resolve}
