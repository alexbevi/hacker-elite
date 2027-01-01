-- SPDX-License-Identifier: GPL-3.0-or-later
local adapters = (...).task_presenter_adapters

local function resolve(kind, requested)
  local adapter = requested == kind and adapters.for_kind(kind) or adapters.normalize_canvas_alias(kind, requested)
  host.command(adapter, adapters.capability(kind, adapter))
  return nil
end

return {resolve = resolve}
