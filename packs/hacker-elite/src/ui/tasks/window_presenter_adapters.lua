-- SPDX-License-Identifier: GPL-3.0-or-later
local file_tools = (...).file_tool_registration

local shared = {
  ["agent-directory"] = "canvas-task",
  ["revelation-tracker"] = "canvas-task",
  ["ip-lookup"] = "canvas-task",
  ["motion-sensor"] = "gateway-device",
  ["self-destruct"] = "gateway-device",
}

local function for_kind(kind)
  if file_tools.layout_for(kind) then return "file-tool" end
  return shared[kind] or kind or ""
end

return {for_kind = for_kind}
