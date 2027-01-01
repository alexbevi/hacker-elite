-- SPDX-License-Identifier: GPL-3.0-or-later

local name_tree = (...).name_tree

local function run(count)
    name_tree.visit(count, host.name_compare, host.visit)
    return nil
end

return {run = run}
