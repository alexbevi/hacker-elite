-- SPDX-License-Identifier: GPL-3.0-or-later
local function select_policies()
  host.bind("tasks.cpu-cycle-flow", "tasks.cpu-traversal", "tasks.selection", "tasks.cpu-policy")
  return nil
end

return {select = select_policies}
