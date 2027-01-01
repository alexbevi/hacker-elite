-- SPDX-License-Identifier: GPL-3.0-or-later
local file_tools = (...).file_tool_registration

local gateway = {
  ["motion-sensor"] = true,
  ["self-destruct"] = true,
}

local shared = {
  ["agent-directory"] = "canvas-task",
  ["revelation-tracker"] = "canvas-task",
  ["ip-lookup"] = "canvas-task",
  ["trace-tracker"] = "canvas-task",
}

local function for_kind(kind)
  if file_tools.layout_for(kind) then return "file-tool" end
  if gateway[kind] then return "canvas-task" end
  return shared[kind] or kind or ""
end

local function normalize_canvas_alias(kind, adapter)
  if gateway[kind] and adapter == "gateway-device" then
    return "canvas-task"
  end
  if adapter == kind and for_kind(kind) == "canvas-task" then
    return "canvas-task"
  end
  return adapter
end

local function capability(kind, adapter)
  if adapter == "canvas-task" and gateway[kind] then
    return "gateway.device"
  end
  return kind
end

return {for_kind = for_kind, normalize_canvas_alias = normalize_canvas_alias, capability = capability}
