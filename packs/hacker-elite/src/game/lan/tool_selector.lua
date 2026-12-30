-- SPDX-License-Identifier: GPL-3.0-or-later

local function select_tool(tool)
  local work = "tasks.lan-" .. tool
  local phase = work .. "-flow"
  local admission = "tasks.lan-discovery-admission"
  if tool == "scan" then
    host.bind(work, phase, admission)
  else
    host.bind(work, phase, admission, "tasks.lan-target-admission")
  end
  return nil
end

return { select = select_tool }
