-- SPDX-License-Identifier: GPL-3.0-or-later
local name_tree = (...).name_tree

local function run(count)
  for _, index in ipairs(name_tree.preorder(count, host.company_compare)) do
    host.visit(index)
  end
  return nil
end

return {run = run}
